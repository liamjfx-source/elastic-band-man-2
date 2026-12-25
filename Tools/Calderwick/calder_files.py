"""Stream large private package hashes using absolute Windows file paths."""
from pathlib import Path
import hashlib
import os

def file_path(path):
    raw=str(Path(path).absolute())
    if os.name!='nt' or raw.startswith('\\\\?\\'):return raw
    if raw.startswith('\\\\'):return '\\\\?\\UNC\\'+raw[2:]
    return '\\\\?\\'+raw

def package_sha(path):
    h=hashlib.sha256()
    with open(file_path(path),'rb') as f:
        for block in iter(lambda:f.read(1048576),b''):h.update(block)
    return h.hexdigest()
