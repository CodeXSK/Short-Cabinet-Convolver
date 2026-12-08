#!/usr/bin/env python3
"""Embed a short mono/stereo WAV. Standard-library only; no normalization or trimming."""
from pathlib import Path
import argparse, math, struct, os
ROOT=Path(__file__).resolve().parent

def load_wav(path):
    raw=Path(path).read_bytes()
    if len(raw)<12 or raw[:4]!=b'RIFF' or raw[8:12]!=b'WAVE':
        raise ValueError('Expected little-endian RIFF/WAVE (not RF64 or compressed audio).')
    fmt=data=None
    i=12
    while i+8<=len(raw):
        tag=raw[i:i+4]; n=struct.unpack_from('<I',raw,i+4)[0]; i+=8
        if i+n>len(raw): raise ValueError('Truncated WAV chunk.')
        if tag==b'fmt ': fmt=raw[i:i+n]
        if tag==b'data' and data is None: data=raw[i:i+n]
        i+=n+(n&1)
    if fmt is None or data is None or len(fmt)<16: raise ValueError('Missing fmt or data chunk.')
    code,ch,rate,_,align,bits=struct.unpack_from('<HHIIHH',fmt)
    if code==0xfffe:
        if len(fmt)<40 or fmt[28:40]!=bytes.fromhex('00001000800000aa00389b71'):
            raise ValueError('Unsupported WAVE_FORMAT_EXTENSIBLE subtype.')
        code=struct.unpack_from('<I',fmt,24)[0]
    if ch not in (1,2): raise ValueError('Use mono or stereo WAV.')
    if not 8000<=rate<=768000: raise ValueError('Source sample rate must be 8–768 kHz.')
    if (code,bits) not in ((1,8),(1,16),(1,24),(1,32),(3,32),(3,64)):
        raise ValueError('Use PCM 8/16/24/32 bit or IEEE float 32/64 bit WAV.')
    width=bits//8
    if align!=width*ch or len(data)%align: raise ValueError('Invalid WAV block alignment.')
    frames=len(data)//align
    if frames<1 or frames/rate>0.250: raise ValueError('IR must be 0–250 ms, with at least one sample. No automatic truncation.')
    left=[];right=[]
    for i in range(frames):
        row=[]
        for c in range(ch):
            at=i*align+c*width
            if code==3: v=struct.unpack_from('<f' if bits==32 else '<d',data,at)[0]
            elif bits==8: v=(data[at]-128)/128
            else: v=int.from_bytes(data[at:at+width],'little',signed=True)/(1<<(bits-1))
            if not math.isfinite(v) or abs(v)>16: raise ValueError('Non-finite or unusually large sample; inspect IR before embedding.')
            row.append(v)
        left.append(row[0]);right.append(row[-1])
    return rate,left,right

def header(rate,l,r):
    text=['#pragma once','#include <array>','namespace cabinet {',f'constexpr int sourceRate = {rate};']
    for name,values in [('left',l),('right',r),('mono',[(a+b)*0.5 for a,b in zip(l,r)])]:
        text.append(f'inline constexpr std::array<float,{len(values)}> {name} = {{')
        text.append(',\n'.join(', '.join(f'{v:.9e}f' for v in values[i:i+8]) for i in range(0,len(values),8)))
        text.append('};')
    text.append('}')
    return '\n'.join(text)+'\n'

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('wav',type=Path);args=ap.parse_args()
    rate,l,r=load_wav(args.wav); h=header(rate,l,r)
    destinations=[ROOT/'Shared'/'CabinetIR.h']+[p/'CabinetIR.h' for sdk in ('SE15','SE16') for p in (ROOT/sdk).glob('ShortCabinet*') if p.is_dir()]
    # Write after validation; temporary files prevent partially written headers.
    for p in destinations:
        tmp=p.with_suffix('.tmp');tmp.write_text(h,encoding='utf-8');os.replace(tmp,p)
    print(f'Embedded {len(l)} frames at {rate} Hz ({len(l)*1000/rate:.3f} ms) in {len(destinations)} headers. Rebuild both SDKs.')
if __name__=='__main__': main()
