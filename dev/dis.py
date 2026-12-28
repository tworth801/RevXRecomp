"""dis.py <ram.bin made by dev/dump> <optable.inc> <start hex> <end hex> | refs <value hex> | find <word hex> ...
Lists the program as it sits in RAM (0x20000000). Registers: bit 4 = file (A/B)."""
import sys,re,struct
ram=open(sys.argv[1],'rb').read(); W=lambda a:struct.unpack_from('<H',ram,((a-0x20000000)>>3)&0x1fffff)[0]; L=lambda a:W(a)|W(a+16)<<16
t=open(sys.argv[2]).read(); ops=re.findall(r'\{"(\w+)",(\d+)\}',t); idx=[int(x) for x in re.findall(r'\d+',t[t.index('kOpIndex'):].split('{',1)[1])]
X20={0x0a80:'CVDXYL',0x0c00:'ADDXYI',0x0040:'IDLE',0x0080:'MWAIT',0x02c0:'SETCSP',0x0260:'RMO?',0x0860:'?',0x0a60:'RPIX'}
def s16(v): return v-65536 if v&0x8000 else v
def ins(a):
    op=W(a); n,w=ops[idx[op>>4]]; w=int(w); f='B' if op&16 else 'A'; s=(op>>5)&15; d=op&15; k=(op>>5)&31; p=a+16; txt=n
    if n in('unimpl','illop'): txt='.word/020'
    if 0x0c00<=op<0x0c20 : txt='addxyi';w=2
    r=f'{f}{s},{f}{d}'; ex=''
    if n.startswith('j_'):
        lo=op&15
        if n[-1]=='0' and not lo: w=1; ex=f'-> {(p+16+s16(W(p))*16)&0xffffffff:08x}'
        elif n[-1]=='8' and not lo: w=2; ex=f'-> {L(p):08x}'
        else:
            b=op&255; b=b-256 if b&128 else b; ex=f'-> {p+b*16:08x}'
        r=''
    elif n=='callr': w=1; ex=f'-> {(p+16+s16(W(p))*16)&0xffffffff:08x}'; r=''
    elif n=='calla': w=2; ex=f'-> {L(p):08x}'; r=''
    elif n.startswith('dsjs'): ex=f'{f}{d} -> {(p-((op>>5)&31)*16) if op&0x400 else p+((op>>5)&31)*16:08x}'; r=''
    elif n.startswith('dsj'): w=1; ex=f'{f}{d} -> {p+16+s16(W(p))*16:08x}'; r=''
    elif re.match(r'(movk|addk|subk|btst_k|sla_k|sll_k|sra_k|srl_k|rl_k|cmpk)',n): r=f'{k or 32},{f}{d}'
    elif w: ex='#'+(f'{W(p):04x}' if w==1 else f'{L(p):08x}' if w==2 else ' '.join(f'{W(p+16*i):04x}' for i in range(w)))
    return p+16*w,f'{a:08x} {op:04x} {txt:14s} {r:9s} {ex}'
def main():
    c=sys.argv[3]
    if c=='refs':
        for v in sys.argv[4:]:
            v=int(v,16)
            for a in range(0x20800000,0x20fdf000,16):
                if W(a)==(v&0xffff) and W(a+16)==v>>16: print(f'{v:08x} at {a:08x}  prev op {W(a-16):04x} {W(a-32):04x}')
        return
    a,e=int(c,16),int(sys.argv[4],16)
    while a<e: a,s=ins(a); print(s)
main()