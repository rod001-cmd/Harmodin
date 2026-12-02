import sys
def parse(l):
    p=l.split(); mean=float(p[1]); h={}
    for kv in p[2:]:
        k,v=kv.split('='); h[k]=int(v)
    return mean,h
sc=[l.split() for l in open('scenarios3.txt') if l.startswith(('GEN ','TRA '))]
a=[parse(l) for l in open('attendu3.txt') if l.startswith(('GEN ','TRA '))]
b=[parse(l) for l in open('obtenu3.txt') if l.startswith(('GEN ','TRA '))]
STY=["pop","blues","bossa","jazz","soul","neo-soul","gospel","funk","film"]
worst=[]
for s,(ma,ha),(mb,hb) in zip(sc,a,b):
    N=sum(ha.values()); keys=set(ha)|set(hb)
    tv=0.5*sum(abs(ha.get(k,0)-hb.get(k,0)) for k in keys)/N
    top=sorted(ha.items(),key=lambda kv:-kv[1])[:3]
    worst.append((tv,s[0],STY[int(s[1])],int(s[2]),ma,mb,top,[(k,hb.get(k,0)) for k,_ in top]))
worst.sort(reverse=True)
import statistics
print("cas: %d ; distance moyenne %.3f ; mediane %.3f" % (len(worst), statistics.mean(w[0] for w in worst), statistics.median(w[0] for w in worst)))
for w in worst[:8]: print("%.3f %s %-8s L=%+d notes %.2f/%.2f  py %s  c %s" % w)
