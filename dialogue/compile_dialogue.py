# SPDX-License-Identifier: MIT
"""Compile a static country_event script and MD-025 source into ordinary media rows."""
from pathlib import Path
import re, argparse

def parse(text):
    tokens = iter(re.findall(r'"(?:\\.|[^"\\])*"|#[^\n]*|[{}=]|[^\s{}="#]+',text.lstrip('\ufeff')))
    stack = [[]]
    for token in tokens:
        if token.startswith('#'):
            continue
        if token == '{':
            child = []
            stack[-1].append(child)
            stack.append(child)
        elif token == '}':
            if len(stack)==1:
                raise ValueError('unmatched }')
            stack.pop()
        else:
            stack[-1].append(token.strip('"'))
    if len(stack)!=1:
        raise ValueError('missing }')
    return stack[0]

def fields(node,name):
    return [x for k,eq,x in zip(node,node[1:],node[2:]) if k==name and eq=='=']

def atom(node,name):
    values=fields(node,name)
    if len(values)!=1 or not isinstance(values[0],str) or not re.fullmatch(r'[A-Za-z0-9_.-]+',values[0]):
        raise ValueError('expected one literal '+name)
    return values[0]

def compile_rows(events,source,mod):
    block=parse(source)
    if len(block)!=3 or block[:2]!=['dialogue_videos','='] or not isinstance(block[2],list):
        raise ValueError('expected dialogue_videos block')
    items=block[2]
    if len(items)%3:
        raise ValueError('truncated mapping')
    films={}
    for i in range(0,len(items),3):
        key,eq,path=items[i:i+3]
        if eq!='=' or key in films or not re.fullmatch(r'mis/event_videos/[A-Za-z0-9_-]+\.mjf',path):
            raise ValueError('invalid or duplicate mapping '+str(key))
        films[key]=path
    rows=[]
    seen=set()
    used=set()
    for event in fields(parse(events),'country_event'):
        ids=fields(event,'id')
        if not ids:continue
        options=fields(event,'option')
        keys=[atom(event,'id')+'.video']
        for option in options:
            names=fields(option,'name')
            keys.append(names[0]+'.video' if names and isinstance(names[0],str) and fields(option,'is_dialog_only')==['yes'] and fields(option,'response_text') else None)
        if not any(k in films for k in keys):continue
        sprite='GFX_mis_dialogue'
        if ids[0] in seen:
            raise ValueError('duplicate event')
        seen.add(ids[0])
        for pos,key in enumerate(keys):
            if key not in films:continue
            if key in used:raise ValueError('ambiguous video '+key)
            used.add(key)
            path=films[key]
            if not (mod/path).is_file():continue
            rows.append(f'{sprite}|{ids[0]}|{pos}|{key} = "{path}"\n')
    if used!=films.keys():
        raise ValueError('unbound video '+str(films.keys()-used))
    return ''.join(rows) or '# static fallback\n'

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mod', type=Path)
    parser.add_argument('events', type=Path)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args=parser.parse_args()
    data=compile_rows(args.events.read_text('utf-8-sig'),args.source.read_text('utf-8-sig'),args.mod)
    args.output.parent.mkdir(exist_ok=True,parents=True)
    args.output.write_bytes(data.encode())
