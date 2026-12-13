import sys, uuid, os, re
sys.path.insert(0,'.'); from ext import blocks
D=os.path.expanduser('~/Desktop')
def pick(path, i0):
    for n,h,i,j,b in blocks(path):
        if i==i0: return b
    raise SystemExit('brak bloku %s %d'%(path,i0))
proba=f"{D}/SPLICE AI/SZABLON/.robocze/smooth_jazz_f/proba.rpp"
rhodes=pick(proba,4207); ezb=pick(proba,12828)
piano=pick(f"{D}/STOKŁOSA/5. Godzina/Fortepian klasycznie/Fortepian klasycznie v03.rpp",2331)
gtr=pick(f"{D}/REAPER RELATED/1.1 FUTUROPOLIS/0003 - LIRAEL-9 PREZENTACJA AI I GENERATYWNYCH/LIRAEL9 - POKAZY WTYCZEK GENERATYWNYCH I AI.RPP",6726)
jazz=['<VST "VST3i: Sekcja Krzemowa Jazz (Sekcja Krzemowa)" Sekcja_Krzemowa_Jazz.vst3 0 "" 328027768{ABCDEF019182FAEB536B4B7A536B4A7A} ""','>']
tmpl=open(os.path.expanduser('~/Library/Application Support/REAPER/TrackTemplates/KONTAKT /K DETE SESION HORN.RTrackTemplate'),encoding='utf-8').read().replace('\r\n','\n').strip('\n').split('\n')
def g(): return '{'+str(uuid.uuid4()).upper()+'}'
def col(r,gg,b): return (r | gg<<8 | b<<16) | 0x1000000
def ind(lines,n): return [' '*n+l if not l.startswith(' ') else ' '*n+l.strip() for l in lines]
def fxchain(vst):
    out=['<FXCHAIN','  SHOW 0','  LASTSEL 0','  DOCKED 0','  BYPASS 0 0 0']
    out+=['  '+vst[0]]+['    '+x for x in vst[1:-1]]+['  >']
    out+=['  FLOATPOS 0 0 0 0','  FXID '+g(),'  WAK 0 0','>']
    return out
def track(name,color,rec='REC 0 0 1 0 0 0 0 0',isbus='ISBUS 0 0',recv=(),fx=None,vol=1.0,mainsend=1):
    L=['<TRACK '+g(),f'  NAME "{name}"',f'  PEAKCOL {color}','  BEAT -1','  AUTOMODE 0','  PANLAWFLAGS 3',f'  VOLPAN {vol} 0 -1 -1 1','  MUTESOLO 0 0 0','  IPHASE 0','  PLAYOFFS 0 1',f'  {isbus}','  BUSCOMP 0 0 0 0 0','  SHOWINMIX 1 0.6667 0.5 1 0.5 0 0 0 0','  FIXEDLANES 9 0 0 0 0',f'  {rec}','  VU 2','  TRACKHEIGHT 0 0 0 0 0 0 0','  INQ 0 0 0 0.5 100 0 0 100','  NCHAN 2','  FX 1','  TRACKID '+g(),'  PERF 0']
    L+=['  '+r for r in recv]
    L+=['  MIDIOUT -1',f'  MAINSEND {mainsend} 0']
    if fx: L+=['  '+x for x in fxchain(fx)]
    L+=['>']; return L
def recvMidi(src,ch): return f"AUXRECV {src} 0 1 0 0 0 0 -1 0 -1:U {ch} -1 ''"
T=[]
# 0 wejście bębnów: uzbrojona, wszystkie wejścia MIDI, odsłuch włączony
T.append(track('BĘBNY MIDI (wejście)',col(90,90,100),rec='REC 1 6112 1 0 0 0 0 0',mainsend=0))
# 1 mózg: dostaje bębny (wszystkie kanały MIDI), folder
T.append(track('SK JAZZ (Sekcja Krzemowa Jazz)',col(30,39,56),isbus='ISBUS 1 1',recv=[recvMidi(0,0)],fx=jazz,mainsend=1))
# 2..6 muzycy: kanał N z mózgu -> kanał 1 instrumentu
cols=[(85,230,214),(169,155,255),(255,190,115),(76,157,255),(255,111,174)]
T.append(track('1 RHODES (Stage-73 V2)',col(*cols[0]),recv=[recvMidi(1,1+32)],fx=rhodes,vol=0.7))
T.append(track('2 BAS (EZbass)',col(*cols[1]),recv=[recvMidi(1,2+32)],fx=ezb,vol=0.8))
# saks z szablonu: podmień nagłówek, dodaj odbiór
sx=[l for l in tmpl]
sx[0]='<TRACK '+g()
sx=[('  NAME "3 SAKS (Session Horns)"' if l.startswith('  NAME ') else l) for l in sx]
sx=[(f'  PEAKCOL {col(*cols[2])}' if l.startswith('  PEAKCOL') else l) for l in sx]
sx=[('  VOLPAN 0.5 0 -1 -1 1' if l.startswith('  VOLPAN') else l) for l in sx]   # saks ~6 dB ciszej
sx=[('  TRACKID '+g() if l.startswith('  TRACKID') else l) for l in sx]
sx=[l for l in sx if not l.startswith('  AUXRECV')]
k=sx.index('  MIDIOUT -1'); sx.insert(k,'  '+recvMidi(1,3+32))
T.append(sx)
T.append(track('4 FORTEPIAN (Piano V2)',col(*cols[3]),recv=[recvMidi(1,4+32)],fx=piano,vol=0.7))
gt=track('5 GITARA (Kontakt Electric Neon)',col(*cols[4]),isbus='ISBUS 2 -1',recv=[recvMidi(1,5+32)],fx=gtr,vol=0.6)
T.append(gt)
hdr=f'''<REAPER_PROJECT 0.1 "7.55/macOS-arm64" 1797180552 0
  <NOTES 0 2
    |Sekcja Krzemowa Jazz – patch MIDI.
    |BĘBNY MIDI (wejście) dostaje wszystkie wejścia MIDI i wysyła je do SK JAZZ.
    |SK JAZZ wysyła kanały 1–5 do instrumentów (każdy słucha kanału 1 swojej ścieżki).
    |Play nie jest potrzebny: pierwsze uderzenie bębnów = „raz”, tempo łapane z gry.
  >
  RIPPLE 0 0
  GROUPOVERRIDE 0 0 0 0
  AUTOXFADE 129
  PANLAW 1
  PANMODE 3
  CURSOR 0
  ZOOM 100 0 0
  SAMPLERATE 48000 0 0
  LOCK 1
  GLOBAL_AUTO -1
  TEMPO 96 4 4 0
  PLAYRATE 1 0 0.25 4
  MASTERAUTOMODE 0
  MASTER_NCH 2 2
  MASTER_VOLUME 1 0 -1 -1 1
  MASTER_PANMODE 3
  MASTER_FX 1
  MASTERHWOUT 0 0 1 0 0 0 0 -1
  <PROJBAY
  >'''
out=hdr.split('\n')
for t in T: out+=['  '+l for l in t]
out+=['>']
p=sys.argv[1]; open(p,'w',encoding='utf-8').write('\n'.join(out)+'\n'); print(p, len(out))
