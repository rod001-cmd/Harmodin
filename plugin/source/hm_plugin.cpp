// SPDX-License-Identifier: GPL-3.0-only
// Harmodin VST3 : l'Harmodin du FM-1 en instrument VST3 (Ableton Live, etc.).
// Le coeur est exactement le firmware (src/*.c) compile avec platform/web.c, la plateforme de l'emulateur :
// une passe de loop() par milliseconde, le son par blocs a 44,1 kHz. Ce fichier fait le lien avec l'hote :
//  - le son : 44,1 kHz -> la frequence de l'hote (interpolation cubique) ;
//  - le MIDI de l'hote : les notes deviennent les touches du FM-1 (panel_note) ;
//  - le transport : une horloge MIDI (24 par noire, start / stop) tiree de la position de l'hote ;
//  - l'etat : les memoires et reglages (la « flash » de web.c) sont gardes dans le projet ;
//  - la fenetre : la facade dessinee par panel.c.
// Le code de l'instrument n'existe qu'une fois en memoire : une seule instance joue (les suivantes se taisent).

// (vstsinglecomponenteffect.h doit passer en premier : il renomme le setState / getState de l'editeur)
#include "public.sdk/source/vst/vstsinglecomponenteffect.h"
#include "public.sdk/source/main/pluginfactory.h"
#include "public.sdk/source/vst/vstguieditor.h"
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"
#include "vstgui/vstgui.h"

#include "panel.h"

#if SMTG_OS_LINUX
// Linux : VSTGUI veut la boucle d'evenements de l'hote (repris de vstgui4/plugin-bindings/vst3editor.cpp, licence BSD)
#include "pluginterfaces/gui/iplugview.h"
#include "vstgui/lib/platform/linux/x11frame.h"
namespace VSTGUI {
class HmRunLoop : public IRunLoop,
				public AtomicReferenceCounted
{
public:
	struct EventHandler : Steinberg::Linux::IEventHandler, public Steinberg::FObject
	{
		VSTGUI::IEventHandler* handler {nullptr};

		void PLUGIN_API onFDIsSet (Steinberg::Linux::FileDescriptor) override
		{
			if (handler)
				handler->onEvent ();
		}
		DELEGATE_REFCOUNT (Steinberg::FObject)
		DEFINE_INTERFACES
			DEF_INTERFACE (Steinberg::Linux::IEventHandler)
		END_DEFINE_INTERFACES (Steinberg::FObject)
	};
	struct TimerHandler : Steinberg::Linux::ITimerHandler, public Steinberg::FObject
	{
		VSTGUI::ITimerHandler* handler {nullptr};

		void PLUGIN_API onTimer () final
		{
			if (handler)
				handler->onTimer ();
		}
		DELEGATE_REFCOUNT (Steinberg::FObject)
		DEFINE_INTERFACES
			DEF_INTERFACE (Steinberg::Linux::ITimerHandler)
		END_DEFINE_INTERFACES (Steinberg::FObject)
	};

	bool registerEventHandler (int fd, VSTGUI::IEventHandler* handler) final
	{
		if(!runLoop)
			return false;

		auto smtgHandler = Steinberg::owned (new EventHandler ());
		smtgHandler->handler = handler;
		if (runLoop->registerEventHandler (smtgHandler, fd) == Steinberg::kResultTrue)
		{
			eventHandlers.push_back (smtgHandler);
			return true;
		}
		return false;
	}
	bool unregisterEventHandler (VSTGUI::IEventHandler* handler) final
	{
		if(!runLoop)
			return false;

		for (auto it = eventHandlers.begin (), end = eventHandlers.end (); it != end; ++it)
		{
			if ((*it)->handler == handler)
			{
				runLoop->unregisterEventHandler ((*it));
				eventHandlers.erase (it);
				return true;
			}
		}
		return false;
	}
	bool registerTimer (uint64_t interval, VSTGUI::ITimerHandler* handler) final
	{
		if(!runLoop)
			return false;

		auto smtgHandler = Steinberg::owned (new TimerHandler ());
		smtgHandler->handler = handler;
		if (runLoop->registerTimer (smtgHandler, interval) == Steinberg::kResultTrue)
		{
			timerHandlers.push_back (smtgHandler);
			return true;
		}
		return false;
	}
	bool unregisterTimer (VSTGUI::ITimerHandler* handler) final
	{
		if(!runLoop)
			return false;

		for (auto it = timerHandlers.begin (), end = timerHandlers.end (); it != end; ++it)
		{
			if ((*it)->handler == handler)
			{
				runLoop->unregisterTimer ((*it));
				timerHandlers.erase (it);
				return true;
			}
		}
		return false;
	}

	HmRunLoop (Steinberg::FUnknown* runLoop) : runLoop (runLoop) {}
private:
	using EventHandlers = std::vector<Steinberg::IPtr<EventHandler>>;
	using TimerHandlers = std::vector<Steinberg::IPtr<TimerHandler>>;
	EventHandlers eventHandlers;
	TimerHandlers timerHandlers;
	Steinberg::FUnknownPtr<Steinberg::Linux::IRunLoop> runLoop;
};
} // namespace VSTGUI
#endif

#include <atomic>
#include <cmath>
#include <cstring>
#include <vector>

using namespace Steinberg;
using namespace Steinberg::Vst;

#ifndef HM_VERSION_STR
#define HM_VERSION_STR "0.38"
#endif

static std::atomic<void*> g_owner {nullptr}; // l'instance qui joue

//------------------------------------------------------------------------ la fenetre
class HmPanelView : public VSTGUI::CView
{
public:
	HmPanelView (const VSTGUI::CRect& r, std::atomic<bool>* primary)
	: CView (r), primary (primary), buf (PANEL_W * PANEL_S * PANEL_H * PANEL_S, 0xFF1D2230u)
	{
		bmp = VSTGUI::makeOwned<VSTGUI::CBitmap> (VSTGUI::CPoint (PANEL_W, PANEL_H), (double)PANEL_S);
		refresh (true);
	}
	void refresh (bool force)
	{
		if (!panel_draw (buf.data (), primary->load ()) && !force)
			return;
		auto pb = bmp->getPlatformBitmap ();
		if (!pb)
			return;
		auto pa = pb->lockPixels (true);
		if (!pa)
			return;
		uint8_t* base = pa->getAddress ();
		uint32_t bpr = pa->getBytesPerRow ();
		auto fmt = pa->getPixelFormat ();
		const int w = PANEL_W * PANEL_S, h = PANEL_H * PANEL_S;
		for (int y = 0; y < h; y++)
		{
			uint8_t* row = base + (size_t)y * bpr;
			const uint32_t* src = buf.data () + (size_t)y * w;
			for (int x = 0; x < w; x++)
			{
				uint32_t c = src[x];
				uint8_t a = 255, r = (uint8_t)(c >> 16), g = (uint8_t)(c >> 8), b = (uint8_t)c;
				uint8_t* p = row + x * 4;
				switch (fmt)
				{
					case VSTGUI::IPlatformBitmapPixelAccess::kARGB: p[0] = a, p[1] = r, p[2] = g, p[3] = b; break;
					case VSTGUI::IPlatformBitmapPixelAccess::kRGBA: p[0] = r, p[1] = g, p[2] = b, p[3] = a; break;
					case VSTGUI::IPlatformBitmapPixelAccess::kABGR: p[0] = a, p[1] = b, p[2] = g, p[3] = r; break;
					case VSTGUI::IPlatformBitmapPixelAccess::kBGRA: p[0] = b, p[1] = g, p[2] = r, p[3] = a; break;
				}
			}
		}
		pa = nullptr; // (rendre les pixels au bitmap)
		invalid ();
	}
	void draw (VSTGUI::CDrawContext* ctx) override
	{
		bmp->draw (ctx, getViewSize ());
		setDirty (false);
	}
	VSTGUI::CPoint local (const VSTGUI::CPoint& p) const
	{
		return VSTGUI::CPoint (p.x - getViewSize ().left, p.y - getViewSize ().top);
	}
	static int holdOf (const VSTGUI::MouseDownUpMoveEvent& e)
	{
		return e.buttonState.isRight () || e.modifiers.has (VSTGUI::ModifierKey::Control) ||
		       e.modifiers.has (VSTGUI::ModifierKey::Super);
	}
	void onMouseDownEvent (VSTGUI::MouseDownEvent& e) override
	{
		auto p = local (e.mousePosition);
		panel_mouse (0, p.x, p.y, 0, holdOf (e), e.modifiers.has (VSTGUI::ModifierKey::Shift));
		e.consumed = true;
		refresh (false);
	}
	void onMouseMoveEvent (VSTGUI::MouseMoveEvent& e) override
	{
		if (e.buttonState.empty ())
			return;
		auto p = local (e.mousePosition);
		panel_mouse (1, p.x, p.y, 0, 0, 0);
		e.consumed = true;
	}
	void onMouseUpEvent (VSTGUI::MouseUpEvent& e) override
	{
		auto p = local (e.mousePosition);
		panel_mouse (2, p.x, p.y, 0, 0, 0);
		e.consumed = true;
		refresh (false);
	}
	void onMouseCancelEvent (VSTGUI::MouseCancelEvent& e) override
	{
		panel_mouse (2, -1, -1, 0, 0, 0);
		e.consumed = true;
	}
	void onMouseWheelEvent (VSTGUI::MouseWheelEvent& e) override
	{
		auto p = local (e.mousePosition);
		double d = e.deltaY;
		if (e.flags & VSTGUI::MouseWheelEvent::DirectionInvertedFromDevice)
			d = -d;
		panel_mouse (3, p.x, p.y, d, 0, 0);
		e.consumed = true;
	}

private:
	std::atomic<bool>* primary;
	std::vector<uint32_t> buf;
	VSTGUI::SharedPointer<VSTGUI::CBitmap> bmp;
};

class HmEditor : public VSTGUIEditor
{
public:
	HmEditor (void* controller, ViewRect* r, std::atomic<bool>* primary)
	: VSTGUIEditor (controller, r), primary (primary)
	{
	}
	bool PLUGIN_API open (void* parent, const VSTGUI::PlatformType& type) override
	{
		if (frame)
			return false;
		VSTGUI::CRect r (0, 0, PANEL_W, PANEL_H);
		frame = new VSTGUI::CFrame (r, this);
		VSTGUI::IPlatformFrameConfig* config = nullptr;
#if SMTG_OS_LINUX
		VSTGUI::X11::FrameConfig x11;
		x11.runLoop = VSTGUI::owned (new VSTGUI::HmRunLoop (plugFrame));
		config = &x11;
#endif
		frame->open (parent, type, config);
		view = new HmPanelView (r, primary);
		frame->addView (view);
		timer = VSTGUI::makeOwned<VSTGUI::CVSTGUITimer> (
		    [this] (VSTGUI::CVSTGUITimer*) {
			    if (view)
				    view->refresh (false);
		    },
		    30);
		return true;
	}
	void PLUGIN_API close () override
	{
		timer = nullptr;
		view = nullptr;
		if (frame)
		{
			frame->forget ();
			frame = nullptr;
		}
	}

private:
	std::atomic<bool>* primary;
	HmPanelView* view {nullptr};
	VSTGUI::SharedPointer<VSTGUI::CVSTGUITimer> timer;
};

//------------------------------------------------------------------------ l'instrument
class Harmodin : public SingleComponentEffect
{
public:
	static FUnknown* createInstance (void*) { return (IAudioProcessor*)new Harmodin; }

	tresult PLUGIN_API initialize (FUnknown* context) override
	{
		tresult r = SingleComponentEffect::initialize (context);
		if (r != kResultOk)
			return r;
		addAudioOutput (STR16 ("Stereo Out"), SpeakerArr::kStereo);
		addEventInput (STR16 ("MIDI In"), 16);
		void* none = nullptr;
		primary = g_owner.compare_exchange_strong (none, this);
		primaryFlag = primary;
		return kResultOk;
	}
	tresult PLUGIN_API terminate () override
	{
		void* me = this;
		g_owner.compare_exchange_strong (me, nullptr);
		primary = false;
		primaryFlag = false;
		return SingleComponentEffect::terminate ();
	}
	tresult PLUGIN_API setBusArrangements (SpeakerArrangement*, int32 numIns, SpeakerArrangement* outs,
	                                       int32 numOuts) override
	{
		if (numIns == 0 && numOuts == 1 && outs[0] == SpeakerArr::kStereo)
			return SingleComponentEffect::setBusArrangements (nullptr, 0, outs, numOuts);
		return kResultFalse;
	}
	tresult PLUGIN_API canProcessSampleSize (int32 s) override
	{
		return s == kSample32 || s == kSample64 ? kResultTrue : kResultFalse;
	}
	tresult PLUGIN_API setupProcessing (ProcessSetup& s) override
	{
		rate = s.sampleRate > 0 ? s.sampleRate : 44100.0;
		step = 44100.0 / rate;
		return SingleComponentEffect::setupProcessing (s);
	}
	tresult PLUGIN_API setActive (TBool state) override
	{
		if (!state && primary && booted)
			panel_all_notes_off ();
		return SingleComponentEffect::setActive (state);
	}

	//---- l'etat : les memoires et les reglages (la « flash » de l'emulateur)
	tresult PLUGIN_API getState (IBStream* s) override
	{
		if (!s)
			return kResultFalse;
		int32 n = 0;
		const uint8_t* p = nullptr;
		std::vector<uint8_t> copy;
		if (primary && booted)
			n = web_store_len (), p = web_store ();
		else if (!pending.empty ())
			copy = pending, n = (int32)copy.size (), p = copy.data ();
		if (n < 0)
			n = 0;
		uint8_t head[12] = {'H', 'M', 'D', 'S', 1, 0, 0, 0, (uint8_t)n, (uint8_t)(n >> 8), (uint8_t)(n >> 16), 0};
		s->write (head, sizeof head, nullptr);
		if (n)
			s->write ((void*)p, n, nullptr);
		return kResultOk;
	}
	tresult PLUGIN_API setState (IBStream* s) override
	{
		if (!s)
			return kResultFalse;
		uint8_t head[12];
		int32 got = 0;
		if (s->read (head, sizeof head, &got) != kResultOk || got != (int32)sizeof head || memcmp (head, "HMDS", 4))
			return kResultFalse;
		int32 n = head[8] | head[9] << 8 | head[10] << 16;
		std::vector<uint8_t> d ((size_t)n);
		if (n && (s->read (d.data (), n, &got) != kResultOk || got != n))
			return kResultFalse;
		pending = std::move (d);
		havePending = true; // (applique par le fil audio, entre deux blocs, ou au demarrage)
		return kResultOk;
	}

	IPlugView* PLUGIN_API createView (FIDString name) override
	{
		if (FIDStringsEqual (name, ViewType::kEditor))
		{
			ViewRect r (0, 0, PANEL_W, PANEL_H);
			return new HmEditor (this, &r, &primaryFlag);
		}
		return nullptr;
	}

	//---- le son
	tresult PLUGIN_API process (ProcessData& data) override
	{
		primaryFlag = primary;
		if (data.numOutputs < 1 || data.outputs[0].numChannels < 2)
			return kResultOk;
		int32 n = data.numSamples;
		AudioBusBuffers& out = data.outputs[0];
		if (!primary)
		{
			silence (out, n);
			return kResultOk;
		}
		if (!booted || havePending.load ())
			boot ();

		// les evenements de ce bloc, dans l'ordre : MIDI de l'hote et horloge du transport
		ev.clear ();
		if (auto* in = data.inputEvents)
		{
			int32 c = in->getEventCount ();
			for (int32 i = 0; i < c; i++)
			{
				Event e {};
				if (in->getEvent (i, e) != kResultOk)
					continue;
				if (e.type == Event::kNoteOnEvent)
					ev.push_back ({e.sampleOffset, 0, e.noteOn.pitch, e.noteOn.velocity > 0.f});
				else if (e.type == Event::kNoteOffEvent)
					ev.push_back ({e.sampleOffset, 0, e.noteOff.pitch, 0});
			}
		}
		clock (data.processContext, n);
		std::stable_sort (ev.begin (), ev.end (), [] (const Ev& a, const Ev& b) { return a.at < b.at; });

		int32 pos = 0;
		size_t k = 0;
		while (pos < n)
		{
			int32 until = n;
			while (k < ev.size () && ev[k].at <= pos)
				apply (ev[k++]);
			if (k < ev.size () && ev[k].at < until)
				until = ev[k].at;
			render (out, pos, until - pos, data.symbolicSampleSize);
			pos = until;
		}
		while (k < ev.size ())
			apply (ev[k++]);
		return kResultOk;
	}

private:
	struct Ev
	{
		int32 at;
		int kind; // 0 note, 1 octet de temps reel (horloge)
		int a, b;
	};
	std::vector<Ev> ev;
	bool primary {false};
	std::atomic<bool> primaryFlag {false};
	bool booted {false};
	std::atomic<bool> havePending {false};
	std::vector<uint8_t> pending;
	double rate {44100.0}, step {1.0}, t {0.0};
	float hl[4] {}, hr[4] {}; // l'historique de l'interpolation
	uint32_t blkN {0}, blkI {0};
	float bl[64] {}, br[64] {};
	bool wasPlaying {false};

	void boot ()
	{
		if (havePending.exchange (false))
		{
			int32 n = (int32)pending.size ();
			if (n)
			{
				memcpy (web_store (), pending.data (), (size_t)n);
				web_store_set_len (n);
			}
			if (booted)
			{
				panel_all_notes_off ();
				setup (); // (un projet charge pendant que l'instrument tourne : on repart de ses memoires)
			}
		}
		if (!booted)
		{
			web_boot ();
			panel_init ();
			booted = true;
		}
	}
	void apply (const Ev& e)
	{
		if (e.kind == 0)
			panel_note (e.a, e.b);
		else
			web_midi_in ((uint32_t)e.a, 0, 0);
	}
	// l'horloge MIDI (24 par noire) et start / stop, tirees du transport de l'hote
	void clock (ProcessContext* c, int32 n)
	{
		if (!c)
			return;
		bool playing = (c->state & ProcessContext::kPlaying) != 0;
		if (playing && !wasPlaying)
			ev.push_back ({0, 1, 0xFA, 0});
		if (!playing && wasPlaying)
			ev.push_back ({0, 1, 0xFC, 0});
		wasPlaying = playing;
		if (!playing || !(c->state & ProcessContext::kTempoValid) || !(c->state & ProcessContext::kProjectTimeMusicValid))
			return;
		double q0 = c->projectTimeMusic, perSample = c->tempo / 60.0 / rate; // noires par echantillon
		if (perSample <= 0)
			return;
		double tick = std::ceil (q0 * 24.0 - 1e-9);
		for (;; tick += 1.0)
		{
			double at = (tick / 24.0 - q0) / perSample;
			if (at >= n)
				break;
			ev.push_back ({at < 0 ? 0 : (int32)at, 1, 0xF8, 0});
		}
	}
	// un echantillon a 44,1 kHz
	void pull (float& l, float& r)
	{
		if (blkI >= blkN)
		{
			web_render (64);
			memcpy (bl, web_out_l (), sizeof bl);
			memcpy (br, web_out_r (), sizeof br);
			blkN = 64, blkI = 0;
		}
		l = bl[blkI] * 2.f, r = br[blkI] * 2.f; // (web.c rend le niveau du DAC du FM-1, 6 dB plus bas)
		blkI++;
	}
	static inline float cubic (const float* y, float x)
	{
		float c0 = y[1], c1 = 0.5f * (y[2] - y[0]), c2 = y[0] - 2.5f * y[1] + 2.f * y[2] - 0.5f * y[3],
		      c3 = 0.5f * (y[3] - y[0]) + 1.5f * (y[1] - y[2]);
		return ((c3 * x + c2) * x + c1) * x + c0;
	}
	void render (AudioBusBuffers& out, int32 at, int32 n, int32 size)
	{
		for (int32 i = 0; i < n; i++)
		{
			while (t >= 1.0)
			{
				float l, r;
				pull (l, r);
				hl[0] = hl[1], hl[1] = hl[2], hl[2] = hl[3], hl[3] = l;
				hr[0] = hr[1], hr[1] = hr[2], hr[2] = hr[3], hr[3] = r;
				t -= 1.0;
			}
			float l = cubic (hl, (float)t), r = cubic (hr, (float)t);
			t += step;
			if (size == kSample64)
				out.channelBuffers64[0][at + i] = l, out.channelBuffers64[1][at + i] = r;
			else
				out.channelBuffers32[0][at + i] = l, out.channelBuffers32[1][at + i] = r;
		}
		out.silenceFlags = 0;
	}
	static void silence (AudioBusBuffers& out, int32 n)
	{
		for (int32 c = 0; c < out.numChannels; c++)
		{
			if (out.channelBuffers32 && out.channelBuffers32[c])
				memset (out.channelBuffers32[c], 0, sizeof (float) * (size_t)n);
		}
		out.silenceFlags = 3;
	}
	Harmodin () { t = 1.0; }
};

//------------------------------------------------------------------------ la fabrique
BEGIN_FACTORY_DEF ("Harmodin", "https://github.com/rod001-cmd/Harmodin", "")
DEF_CLASS2 (INLINE_UID (0x6A3E1F42, 0x9C1D4B7E, 0xB5A2D8F0, 0x48C7E913), PClassInfo::kManyInstances,
            kVstAudioEffectClass, "Harmodin", 0, "Instrument|Synth", HM_VERSION_STR, kVstVersionString,
            Harmodin::createInstance)
END_FACTORY
