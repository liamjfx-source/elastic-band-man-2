"""Pack the approved stand using only the standard library."""
from hashlib import sha256
import json
from pathlib import Path
from struct import Struct

from embed_rail import PROFILE,profile_bytes

WOOD=Path(__file__).resolve().parent/'WoodlandTrial'
STAND=PROFILE.with_name('rail_stand.json')
MASK=PROFILE.with_name('rail_woodland.json')
HEADER=Struct('<4sIII')
ROW=Struct('<iiiHHHH')


def encode(ground):
    record=json.loads(profile_bytes(STAND))
    if (record['schema']!=1 or len(record['trees'])!=13313 or
        record['profile_sha256']!=sha256(profile_bytes(PROFILE)).hexdigest() or
        record['ground_sha256']!=sha256(ground).hexdigest() or
        record['mask_sha256']!=sha256(profile_bytes(MASK)).hexdigest()):
        raise ValueError('Woodland must match the trial, mask and terrain')
    data=HEADER.pack(b'R48F',1,len(record['trees']),6)+b''.join(ROW.pack(*tree) for tree in record['trees'])
    return data


if __name__=='__main__':
    import argparse
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('cache',type=Path)
    args=cli.parse_args()
    payload=encode((args.cache/'R48Ground.r48').read_bytes())
    dest=args.cache/'R48Forest.r48f'
    dest.write_bytes(payload)
    print(dest,len(payload),sha256(payload).hexdigest())
