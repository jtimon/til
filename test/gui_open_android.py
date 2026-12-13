"""Opt-in #507 check: python3 test/gui_open_android.py emulator-5554

Run from the checkout root with bin/til and an unlocked disposable emulator.
Uses the SDK platform/build tools used by test/android_smoke.til and JDK tools
on PATH. Installs only a fresh probe package; leaves emulator lifetime to caller.
"""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time
import xml.etree.ElementTree as ET
import zipfile

SDK = Path(os.environ.get('ANDROID_HOME', Path.home() / 'Android/Sdk'))
TOOLS = SDK / 'build-tools/36.0.0'
PLATFORM = SDK / 'platforms/android-37.0/android.jar'
PKG = 'org.til.openprobe'


def run(*args, **kw):
    return subprocess.check_output(args, timeout=180, **kw)


def apk(stage, target, abi):
    run('bin/til', 'build', '--jni', '--target=' + target, 'test/android_open.til')
    jar = Path('gen/lib/android_open.jar').resolve()
    classes = stage / 'classes'; classes.mkdir()
    run('javac', '-source', '8', '-target', '8', '-classpath', os.pathsep.join(map(str, (PLATFORM, jar))),
        '-d', classes, 'test/AndroidOpenActivity.java')
    run('jar', 'cf', stage/'app.jar', '-C', classes, '.')
    run(TOOLS/'d8', '--min-api', '28', '--lib', PLATFORM, '--output', stage, stage/'app.jar', jar)
    manifest = stage/'AndroidManifest.xml'
    manifest.write_text(f'''<manifest xmlns:android="http://schemas.android.com/apk/res/android" package="{PKG}">
<uses-sdk android:minSdkVersion="28" android:targetSdkVersion="35"/>
<application android:label="Til Open probe" android:extractNativeLibs="false">
<activity android:name=".AndroidOpenActivity" android:exported="true"/>
<provider android:name=".AndroidOpenActivity$Source" android:authorities="{PKG}.documents" android:exported="true"
 android:grantUriPermissions="true" android:permission="android.permission.MANAGE_DOCUMENTS">
<intent-filter><action android:name="android.content.action.DOCUMENTS_PROVIDER"/></intent-filter></provider>
</application></manifest>''')
    unsigned = stage/'unsigned.apk'
    run(TOOLS/'aapt2','link','--manifest',manifest,'-I',PLATFORM,'-o',unsigned)
    with zipfile.ZipFile(unsigned,'a') as app, zipfile.ZipFile(jar) as jni:
        app.write(stage/'classes.dex','classes.dex')
        prefix = f'til/android_open/native/{target}/'
        libs = [n for n in jni.namelist() if n.startswith(prefix) and n.endswith('.so')]
        assert len(libs) == 4, libs
        for n in libs: app.writestr('lib/'+abi+'/'+Path(n).name,jni.read(n))
    aligned = stage/'aligned.apk'; signed = stage/'open.apk'
    run(TOOLS/'zipalign','-P','16','-f','4',unsigned,aligned)
    run('keytool','-genkeypair','-keystore',stage/'test.p12','-storepass','android','-keypass','android',
        '-alias','test','-keyalg','RSA','-dname','CN=Til Open probe','-validity','2')
    run(TOOLS/'apksigner','sign','--ks',stage/'test.p12','--ks-pass','pass:android','--out',signed,aligned)
    return signed


def main(serial):
    def adb(*args): return run(SDK/'platform-tools/adb','-s',serial,*args).decode()
    def shell(*args): return adb('shell',*args)
    abi = shell('getprop','ro.product.cpu.abi').strip()
    target = {'x86_64':'android-x64','arm64-v8a':'android-arm64'}[abi]
    assert serial.startswith('emulator-'), 'use a disposable emulator'
    assert 'package:'+PKG not in shell('pm','list','packages','-u',PKG).splitlines()

    def nodes():
        dump = adb('exec-out','uiautomator','dump','/dev/tty')
        start = dump.find('<hierarchy'); end = dump.find('</hierarchy>')
        if start < 0 or end < 0: return []  # transient window transition
        return [n.attrib for n in ET.fromstring(dump[start:end+12]).iter('node')]
    def wait_for(*labels, read_failure=False):
        deadline = time.monotonic()+30
        while time.monotonic()<deadline:
            tree=nodes()
            texts={s:n for n in tree for s in (n['text'],n['content-desc']) if s}
            if all(s in texts for s in labels) and (not read_failure or any(
                t.startswith('Read failed:') and 'document unavailable' in t for t in texts)):
                return texts
        raise AssertionError((labels,list(texts)))
    def tap(label):
        n=wait_for(label)[label]; x,y,r,b=map(int,re.findall(r'\d+',n['bounds']))
        shell('input','tap',str((x+r)//2),str((y+b)//2))
    def picker():
        tap('Open file')
        # Older DocumentsUI versions start at Recents instead of INITIAL_URI.
        tree=nodes()
        if not any(n['text']=='note.txt' for n in tree):
            tap('Show roots'); tap('Til test documents')
        wait_for('note.txt','unavailable.txt')

    with tempfile.TemporaryDirectory(dir='tmp',prefix='android-open-') as d:
        signed=apk(Path(d).resolve(),target,abi); adb('install','-R',signed)
        try:
            shell('am','start','-W','-n',PKG+'/.AndroidOpenActivity')
            picker(); tap('note.txt'); note='T\u00e9'
            wait_for('Opened','note.txt',note,'Clean')
            tap('Document text'); shell('input','keyevent','KEYCODE_MOVE_END'); shell('input','text','%sunsaved')
            wait_for('Edited','Unsaved',note+' unsaved'); shell('input','keyevent','BACK')
            picker(); shell('input','keyevent','BACK'); wait_for('Cancelled','Unsaved','note.txt',note+' unsaved')
            picker(); tap('unavailable.txt'); wait_for('Unsaved','note.txt',note+' unsaved',read_failure=True)
            print('PASS Android picker: Open, Cancel and read failure on',serial,abi)
        finally: adb('uninstall',PKG)


if __name__=='__main__': main(sys.argv[1])
