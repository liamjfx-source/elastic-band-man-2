"""Play-trace and parser checks only. Never evidence of a native run."""
from pathlib import Path
import sys
import tempfile

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Tools"))
import receipt


def fail(call):
    try:
        call()
    except ValueError:
        return
    raise RuntimeError("permissive witness")


def events(path):
    values=[(s[1],int(s[2])) for s in (line.split() for line in path.read_text().splitlines()) if s and s[0]=="SIM"]
    split=values.index(("begin",1))
    return values[:split],values[split:]


def run(root):
    for route in ("roof","canal"):
        first,cold=events(root/(route+".observe"))
        opening="full" if route=="roof" else "skip"
        practice=route=="roof"
        slot="7"*32
        def verify(ev=first,load=cold,version="AB67DD27",profile=slot,finish=3):
            pages=[("write",slot,1,0,"01234567",0),("write",slot,2,14,"AB67DD27",finish)]
            reread=[("read",profile,2,14,version,3)]
            return receipt.validate((ev,pages),[(load,reread)],route,opening,practice,True)
        result=verify()
        receipt.need(result["cold_reads"]==1 and result["failures_observed"]==0,"scripted route")
        for gone in (("handover",1),("lenses",1),("stopped",3),("phase",5),("stopped",12),
                     ("motion",6),("welcome",7),("file",1),("camp",3),("awake",1),
                     ("motion",4) if practice else ("shutter",1),
                     ("practice",16383) if practice else ("skip",1)):
            fail(lambda:verify([e for e in first if e!=gone]))
        fail(lambda:verify(load=[e for e in cold if e[0]!="stash"]))
        fail(lambda:verify(profile="8"*32))
        fail(lambda:verify(version="DEADBEEF"))
        fail(lambda:verify(finish=2))
        fail(lambda:verify(first+first))
        bench=first[:first.index(("room",2))]
        receipt.events_for(bench,"first",opening,practice,False)
        fail(lambda:receipt.events_for(bench,"first",opening,not practice,False))
    # Tiny syntax fixture, kept in memory and in a disposable temporary
    # directory. It contains no route or manufactured gameplay evidence.
    header="\n".join(("BTE COIL 47 bones 15 clips","BTE Sound 45 assets","BTE MOUNT -2",
                      "BTE OBS begin 0",f"BTE PAGE write {slot} 1 0 ABCD0123 0"))
    for problem in ("BTE HOLD x","BTE SAVE HOLD y","Fatal error:","BTE PAGE write",
                    "BTE OBS bad",f"BTE PAGE write {slot} 3 0 ABCD0123 0","BTE OBS begin 0"):
        fail(lambda:receipt.parse(header+"\n"+problem))
    with tempfile.TemporaryDirectory() as scratch:
        path=Path(scratch)/"syntax.log"
        for codec in ("utf-16","utf-8","utf-8-sig"):
            path.write_bytes(header.encode(codec))
            parsed,stamp=receipt.clean_log(path)
            receipt.need(len(stamp)==64 and parsed[0]==[("begin",0)],"syntax")
            fail(lambda:receipt.validate(parsed,[parsed],"first","full",False,False))
    print("Portable observation checks passed for both routes, both films, cold resume and 46 incomplete inputs. No native evidence.")


if __name__=="__main__":
    run(Path(sys.argv[1]))
