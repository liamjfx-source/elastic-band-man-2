"""Summarise a private -BTEObserve session. No game access or screen claims.

Run on explicit copies of completed text logs. No directory discovery,
writes to logs, reads of active saves, or network access. Every requirement
is an ordered state observation, never an instruction to the player.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path


def need(flag, reason):
    if not flag:
        raise ValueError(reason)


def ordered(events, expected, label):
    begin=0
    for tag,value in expected:
        for pos in range(begin,len(events)):
            if events[pos]==(tag,value):
                begin=pos+1
                break
        else:
            raise ValueError(f"{label} needs {tag} {value} after observation {begin}")
    return begin


def track(events, key):
    return [n for tag,n in events if tag==key]


def segment(events, room):
    # Training is reached from containment. Only the first cuff test counts.
    start=events.index(("room",room))
    end=next((i for i in range(start+1,len(events)) if events[i][0]=="room"),len(events))
    return events[start:end]


def events_for(events, goal, film, training, upgraded):
    need(goal in ("first","roof","canal") and film in ("full","skip"),"unknown route")
    need(track(events,"begin")==[0],"expected a fresh chapter")
    shots=track(events,"shot")
    need(shots and shots==list(range(len(shots))) and len(shots)<=11,"shot(s) absent or out of order")
    if film=="full":
        need(len(shots)==11 and ("skip",1) not in events,"watch all eleven shots")
    else:
        need(("skip",1) in events,"skip input was not accepted")
    need(track(events,"handover")==[1],"no observed transfer to control")
    rooms=track(events,"room")
    expected=[0]+([15,0] if training else [])+list(range(1,2 if goal=="first" else 15))
    need(rooms==expected,"unexpected room order or route stopped early")
    if training:
        need(16383 in track(segment(events,15),"practice"),"complete all fourteen practice lessons")
    observed=[]
    def check(room,title,*steps):
        ordered(segment(events,room),steps,title)
        observed.append(title)
    check(0,"cuff held",("lenses",0),("cuff",0),("cuff",1),("cuff",3),
          ("hand",1),("hand",2),("hand",3),("ties",1),("stopped",0),("cuff",7))
    check(1,"bench camera",("drawer",1),("balls",6),("ties",2),("hand",4),("hand",5),("lenses",1))
    if goal=="first":
        return observed
    press=segment(events,2)
    need(("ties",12) in press and {2,3}<=set(track(press,"stopped")),"both compression releases")
    observed.append("two press restraints")
    check(3,"laser",("ties",16),("stopped",4))
    check(4,"turbine",("ties",32),("stopped",5),("motion",3))
    check(5,"coolant trolley",("ties",192),("hand",5),("lenses",3),("stopped",6))
    check(6,"live floor",("ties",256),("motion",3),("motion",3))
    check(7,"furnace",("ties",1536),("stopped",9),("stopped",10))
    check(8,"shaft",("motion",5),("ties",2048),("motion",5))
    check(9,"file",("file",1))
    check(10,"two arms and launch",("phase",1),("phase",5),("ties",4096),("stopped",12),("phase",6),
          ("arms",1),("phase",5),("ties",8192),("stopped",13),("phase",6),("arms",2),
          ("ties",16384),("hand",5),("motion",6))
    if goal=="roof":
        check(11,"crane awning gutter and stretch",("motion",3),("motion",4),("motion",8),("motion",2))
    else:
        check(11,"canal shelter",("canal",1),("shutter",1),("shutter",0))
    check(12,"welcome",("ties",32768),("hand",5),("lenses",7),("motion",3),("motion",3),
          ("welcome",1),("welcome",3),("welcome",7),("welcome",15))
    check(13,"boarding",("motion",7))
    check(14,"first home",("camp",1),("camp",3),("camp",5),("camp",13),("stash",1),("camp",29),("awake",1))
    if upgraded:
        check(14,"expansion",("camp",61),("camp",125))
    return observed


def clean_log(path):
    need(path.suffix.lower()==".log" and path.is_file() and not path.is_symlink(),"expected one regular .log file")
    need(0<path.stat().st_size<=128*1024*1024,"use an untruncated development session under 128 MiB")
    data=path.read_bytes()
    text=data.decode("utf-16" if data.startswith((b"\xff\xfe",b"\xfe\xff")) else "utf-8-sig")
    return parse(text),hashlib.sha256(data).hexdigest()


def parse(log):
    need(not re.search(r"BTE (?:SAVE )?HOLD|Fatal error:|Assertion failed:|ensure condition failed|"
                       r"Unhandled Exception|Failed to compile Material",log,re.I),"hold or native error in log")
    need("BTE COIL 47 bones 15 clips" in log and "BTE Sound 45 assets" in log,
         "no confirmed hero and audio load")
    need("BTE MOUNT " in log,"no stage load")
    events=[];pages=[]
    for raw in log.splitlines():
        line=raw.rstrip()
        if "BTE OBS " in line:
            item=re.search(r"BTE OBS ([a-z]+) (-?[0-9]+)$",line)
            need(item,"malformed observation")
            events.append((item[1],int(item[2])))
        if "BTE PAGE " in line:
            item=re.search(r"BTE PAGE (write|read) ([0-9A-Fa-f]{32}) ([1-9][0-9]*) ([0-9]+) ([A-F0-9]{8}) ([0-3])$",line)
            need(item,"malformed page")
            pages.append((item[1],item[2],int(item[3]),int(item[4]),item[5],int(item[6])))
    need(events and len(track(events,"begin"))==1 and pages,"use one complete session per log")
    need(len({p[1] for p in pages})==1,"mixed slot identities")
    need(all(p[0]=="write" and p[2]==q[2]+1 for q,p in zip(pages,pages[1:])),"nonconsecutive journal")
    return events,pages


def validate(first,resumes,goal,film,training,upgraded):
    need(goal!="first" or not upgraded,"upgrades require an island route")
    events,pages=first
    steps=events_for(events,goal,film,training,upgraded)
    need(pages[0][0]=="write" and pages[0][2:4]==(1,0),"first checkpoint missing")
    room=1 if goal=="first" else 14
    need(pages[-1][3]==room,"last page is in another room")
    goal_marker=1 if room==1 else 3 if upgraded else 2
    need(pages[-1][5]==goal_marker,"the published checkpoint predates the goal")
    need(resumes,"supply a separate cold resume")
    for next_events,next_pages in resumes:
        need(track(next_events,"begin")==[1] and not track(next_events,"shot"),"expected cold resume without intro")
        need(next_pages[0][0]=="read" and next_pages[0][1:]==pages[-1][1:],"different slot, generation, room or canonical record")
        need(track(next_events,"room")==[room],"resume stopped outside the goal")
        need(track(next_events,"lenses")==[1 if room==1 else 7],"lost camera state")
        if room==14:
            ordered(next_events,[("camp",125 if upgraded else 29),("stash",1),("timber",1 if upgraded else 0),("awake",1)],"resumed home")
        need(next_pages[-1][3]==room,"resume advanced past goal")
        pages=next_pages
    return dict(route=goal,film=film,training=training,upgraded=upgraded,stages=steps,
                cold_reads=len(resumes),last_generation=pages[-1][2],failures_observed=sum(n!=0 for n in track(events,"failure")))


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--run",type=Path,required=True)
    cli.add_argument("--resume",action="append",type=Path,required=True)
    cli.add_argument("--goal",choices=("first","roof","canal"),required=True)
    cli.add_argument("--film",choices=("full","skip"),required=True)
    cli.add_argument("--training",action="store_true")
    cli.add_argument("--upgraded",action="store_true")
    args=cli.parse_args()
    parts=[clean_log(p) for p in [args.run,*args.resume]]
    need(len(set(h for _,h in parts))==len(parts),"repeated log")
    result=validate(parts[0][0],[part for part,_ in parts[1:]],args.goal,args.film,args.training,args.upgraded)
    result["log_sha256"]=[h for _,h in parts]
    result["scope"]="State observations only. Inspect play, controls, sound, frame time, character and footage separately."
    print(json.dumps(result,indent=2))


if __name__=="__main__":
    try:
        main()
    except (OSError,UnicodeError,ValueError,IndexError) as error:
        raise SystemExit(f"INCOMPLETE — {error}") from error
