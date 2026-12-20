'''Recover the build resource from the verified 1.8.104 release without executing it.'''
import hashlib
from pathlib import Path
import sys
import zipfile
import pefile

def check(data, expected):
    if hashlib.sha256(data).hexdigest() != expected:
        raise SystemExit('Unexpected SHA-256. Use the official v1.8.104 release ZIP.')

if len(sys.argv) != 2:
    raise SystemExit('Usage: python prepare_data.py path-to-release.zip')
with zipfile.ZipFile(sys.argv[1]) as archive:
    dll = archive.read('dinput8.dll')
check(dll, 'f759b38bcf2ccf98a7622ec789173991fe85ea7b1e73b99deed7a27f89fe294a')
pe = pefile.PE(data=dll, fast_load=True)
pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_RESOURCE']])
resource, = [lang.data.struct for group in pe.DIRECTORY_ENTRY_RESOURCE.entries
             if group.id == 10 for item in group.directory.entries if item.id == 101
             for lang in item.directory.entries]
data = pe.get_data(resource.OffsetToData, resource.Size)
check(data, '49f3c324bb3dd4a3ef30f5c295e6aabe3736a747fabc4f90f3dd0132f51e1135')
target = Path(__file__).resolve().parent / 'runtime-data' / 'Tekken8Accessibility.dat'
target.parent.mkdir(exist_ok=True)
target.write_bytes(data)
print('Verified localization resource written to', target)
