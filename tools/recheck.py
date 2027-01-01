"""Check macOS Audio Unit registration on a clean GitHub Actions machine."""
import os, subprocess, sys
from pathlib import Path
if os.getenv('RUNNER_ENVIRONMENT')!='github-hosted' or sys.platform!='darwin':
    sys.exit(2)
subprocess.run(['bash','-euc',r'''
export FAUNA_RENDERER=software
uname -m
id
echo "$HOME"
src="$PWD/build-ci/Fauna_artefacts/Release/AU/Fauna.component"
user="$HOME/Library/Audio/Plug-Ins/Components"
system="/Library/Audio/Plug-Ins/Components"
test ! -e "$user/Fauna.component"
test ! -e "$system/Fauna.component"
mkdir -p "$user"
ditto "$src" "$user/Fauna.component"
codesign --verify --strict --verbose "$user/Fauna.component"
ls -lad "$user/"* | head
touch "$user/Fauna.component"
killall -9 AudioComponentRegistrar || true
sleep 3
auval -a > /tmp/components.txt
wc -l /tmp/components.txt
head -4 /tmp/components.txt
grep -Ei "Umwt|Fauna|Fauv" /tmp/components.txt || true
if auval -v aumu Fauv Umwt; then echo 'Validated in the user folder'; exit; fi
mv "$user/Fauna.component" "$RUNNER_TEMP/Fauna.component"
sudo mkdir -p "$system"
sudo ditto "$src" "$system/Fauna.component"
sudo touch "$system/Fauna.component"
sudo killall -9 AudioComponentRegistrar || true
sleep 3
auval -a >/tmp/components2.txt
wc -l /tmp/components2.txt
grep -Ei "Umwt|Fauna|Fauv" /tmp/components2.txt || true
if auval -v aumu Fauv Umwt; then echo 'Validated in the system folder'; exit; fi
ps -A -o user,comm |grep -E 'Registrar|Audio' || true
/usr/bin/log show --last 2m --style compact --predicate 'process == "AudioComponentRegistrar" AND (eventMessage CONTAINS[c] "fauna" OR eventMessage CONTAINS[c] "error")' |tail -25
exit 1
'''],check=True, timeout=200)
