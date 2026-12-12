# The XOR test in nnmath.bas, step for step in the same order of operations as its MATH commands.
import math
sig=lambda v: 1.0/(1.0+math.exp(-v))
H=4; rate=1.0
w1=[[math.sin((i*4+j+1)*1.7) for j in range(H)] for i in range(2)]
b1=[0.0]*H; w2=[math.sin((j+100)*1.7) for j in range(H)]; b2=0.0
X=[(0.0,0.0),(0.0,1.0),(1.0,0.0),(1.0,1.0)]; T=[0.0,1.0,1.0,0.0]
def fwd(x):
    h=[]
    for j in range(H):
        a=0.0; a+=w1[0][j]*x[0]; a+=w1[1][j]*x[1]; h.append(sig(a+b1[j]))
    a=0.0
    for j in range(H): a+=w2[j]*h[j]
    return h, sig(a+b2)
for e in range(1000):
    for s in range(4):
        x=X[s]; h,y=fwd(x)
        d2=y-T[s]; g2=(-y+1.0)*y; d2=d2*g2
        d1=[(0.0+w2[i]*d2)*((-h[i]+1.0)*h[i]) for i in range(H)]
        for i in range(H): w2[i]=w2[i]+(h[i]*d2)*-rate
        for j in range(H):
            for i in range(2): w1[i][j]=w1[i][j]+(x[i]*d1[j])*-rate
        b2=b2+d2*-rate
        for j in range(H): b1[j]=b1[j]+d1[j]*-rate
for s in range(4): print("%.12f" % fwd(X[s])[1])
