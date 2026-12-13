import sys,re
def blocks(path):
    L=open(path,encoding='utf-8',errors='replace').read().split('\n')
    out=[]
    for i,l in enumerate(L):
        if l.strip().startswith('<VST '):
            ind=len(l)-len(l.lstrip()); j=i+1
            while not (L[j].strip()=='>' and len(L[j])-len(L[j].lstrip())==ind): j+=1
            # find enclosing track name
            k=i; name=''
            while k>0:
                if re.match(r'^\s*NAME ',L[k]) and len(L[k])-len(L[k].lstrip())<ind: name=L[k].strip()[5:]; break
                k-=1
            out.append((name,L[i].strip()[:90],i,j,[x.strip() for x in L[i:j+1]]))
    return out
if __name__=='__main__':
    for n,h,i,j,_ in blocks(sys.argv[1]):
        if re.search(sys.argv[2],h): print(i,j-i,n,'|',h)
