"""Run locally with ~/.venvs/signal47/bin/python test_fx.py [optional MP3 path].

Runs only on the local file using a temporary Chromium profile. No listening files are stored.
"""
from pathlib import Path
from unittest.mock import Mock, patch
import array
import io
import json
import math
import time
import runpy
import subprocess
import sys
import wave

from playwright.sync_api import sync_playwright

PAGE = Path(__file__).resolve().with_name("SidebandFX.html")
PYTHON = PAGE.parents[2] / "Content/Python"


def editor_contract():
    api = Mock()
    api.Paths.convert_relative_path_to_full.return_value = str(PAGE.parents[2])
    with patch.dict(sys.modules, {"unreal": api}):
        mod = runpy.run_path(str(PYTHON / "s47_sideband_fx.py"))
        assert mod["player_file"]() == PAGE
        assert mod["register"]()
        assert api.ToolMenuEntry.call_count == 2
        level = api.get_editor_subsystem.return_value
        folder = api.EditorUtilityLibrary.get_current_content_browser_path
        native = api.AssetToolsHelpers.get_asset_tools.return_value.import_assets_with_dialog
        level.is_in_play_in_editor.return_value = True
        assert not mod["import_render"]()
        level.is_in_play_in_editor.return_value = False
        for path in (None, "/Engine", "/Gameplay", "/All/Plugins"):
            folder.return_value = path
            assert not mod["import_render"]()
        native.assert_not_called()
        folder.return_value = "/Game/Effects"
        assert mod["import_render"]()
        native.assert_called_once_with("/Game/Effects")
        startup = str(PYTHON / "init_unreal.py")
        fx, views = Mock(), Mock()
        with patch.dict(sys.modules, {"s47_sideband_fx": fx, "s47_county_views": None}):
            for args in ("-game", "-run=PythonScript", "-server", "-nullrhi", "-unattended"):
                api.SystemLibrary.get_command_line.return_value = args
                runpy.run_path(startup)
            fx.register.assert_not_called()
            api.SystemLibrary.get_command_line.return_value = "-NoSplash"
            runpy.run_path(startup)
            fx.register.assert_called_once_with()
            sys.modules["s47_county_views"] = views
            runpy.run_path(startup)
            assert fx.register.call_count == 2
            views.register.assert_called_once_with()
    print("PASS editor startup with and without County Views, menu and import guards (mock)")


def fixture():
    return subprocess.run([
        "ffmpeg", "-v", "error", "-f", "lavfi", "-i",
        "aevalsrc=0.35*sin(2*PI*220*t)+0.12*sin(2*PI*910*t):s=44100:d=4",
        "-c:a", "libmp3lame", "-b:a", "192k", "-f", "mp3", "-",
    ], check=True, stdout=subprocess.PIPE).stdout


def check_wav(content, lower, upper):
    with wave.open(io.BytesIO(content)) as f:
        assert f.getnchannels() == 2 and f.getframerate() == 48000 and f.getsampwidth() == 2
        seconds = f.getnframes() / f.getframerate()
        assert lower <= seconds <= upper, seconds
        samples = array.array("h", f.readframes(f.getnframes()))
        assert 200 < max(samples) < 32767, max(samples)
        assert samples[::2] != samples[1::2], "Expected stereo movement"
        return seconds


# Run the exact worklet in Chromium, with identical inputs for each channel and all four
# character endpoints. Check silent input, dry null, mono compatibility, DC and the decay.
WORKLET_TEST = """async () => {
 const r=48000, n=r*3, source=new Float32Array(n);
 for(let j=0;j<r*2;j++)source[j]=.45*Math.sin(j*2*Math.PI*220/r);
 const url='data:text/javascript;charset=utf-8,'+encodeURIComponent(workletCode);
 async function render(p,silent=false) {
  const c=new OfflineAudioContext(2,n,r);
  await c.audioWorklet.addModule(url);
  const s=c.createBufferSource();s.buffer=c.createBuffer(1,n,r);
  if(!silent)s.buffer.copyToChannel(source,0);
  const fx=new AudioWorkletNode(c,'sideband47',{outputChannelCount:[2],processorOptions:{p}});
  s.connect(fx);fx.connect(c.destination);s.start();
  const b=await c.startRendering();let diff=0,mid=0,side=0,dc=0,tail=0,peak=0;
  const l=b.getChannelData(0),h=b.getChannelData(1);
  for(let j=0;j<n;j++){
    const v=(l[j]+h[j])*.5;
    peak=Math.max(peak,Math.abs(l[j]),Math.abs(h[j]));
    if(j>=2*r)tail+=v*v;
    if(j>=r&&j<2*r){diff+=(v-source[j])**2;mid+=v*v;side+=((l[j]-h[j])*.5)**2;dc+=v}
  }
  return [diff/r,mid/r,side/r,dc/r,tail/r,peak]
 }
 const out=[];
 out.push(await render([1,1,1,1,3,1,1,1,0,50]));
 out.push(await render([1,1,1,1,3,1,1,1,1,50],true));
 out.push(await render([0,0,0,0,0,0,0,0,1,120]));
 for(let i=0;i<4;i++)for(let m=0;m<4;m++){
  const p=[0,0,0,0,0,0,0,0,1,50];p[i]=1;p[4+i]=m;
  out.push(await render(p))
 }
 return out
}"""


def check_worklet(page):
    dry, silent, neutral, *profiles = page.evaluate(WORKLET_TEST)
    assert dry[0] == neutral[0] == silent[-1] == 0, (dry, neutral, silent)
    for index, stats in enumerate(profiles):
        diff, mid, side, dc, tail, peak = stats
        assert all(math.isfinite(x) for x in stats)
        assert diff > .0001 and mid > .00001 and peak < 1, (index, stats)
        if 4 <= index < 8:
            assert abs(dc) < .004, (index, stats)
        if 8 <= index < 12:
            assert side > .001, (index, stats)
        if index >= 12:
            assert tail > .00001, (index, stats)
    print("PASS actual audio worklet: 16 variations at 50 BPM, no noise floor, dry null, DC, stereo, tails")


def until(page, expression, timeout=10000):
    # Playwright's injected string polling needs unsafe-eval. Keep the real CSP on.
    deadline = time.monotonic() + timeout / 1000
    while time.monotonic() < deadline:
        if page.evaluate(expression):
            return
        page.wait_for_timeout(45)
    raise AssertionError((expression, page.locator("#status").text_content(),
                          page.evaluate("[playing,loop,clock(),origin,ctx?.state,ctx?.currentTime,runID]")))


def browser_test(mp3=None):
    data = fixture()
    with sync_playwright() as driver:
        browser = driver.chromium.launch()
        page = browser.new_page(viewport={"width": 1280, "height": 850})
        errors = []
        page.on("pageerror", lambda e: errors.append(str(e)))
        page.route("http://**/*", lambda route: route.abort())
        page.route("https://**/*", lambda route: route.abort())
        page.goto(PAGE.as_uri())
        assert page.locator(".dial").count() == 4
        for width in (360, 390, 720, 768, 1024, 1366):
            page.set_viewport_size({"width": width, "height": 800})
            assert page.evaluate("document.documentElement.scrollWidth<=innerWidth"), width
        check_worklet(page)
        page.locator("#file").set_input_files({"name": "dry.mp3", "mimeType": "audio/mpeg", "buffer": data})
        until(page, "track.numberOfChannels===1 && track.duration<5")
        page.click("#play")
        until(page, "playing && clock()>.1 && energy>.005", timeout=6000)
        page.evaluate("window.previousSource=source")
        for dial in page.locator(".dial").all():
            dial.press("End")
            assert dial.get_attribute("aria-valuenow") == "100"
        page.select_option("#preset", "1")
        page.click("#bypass")
        assert page.evaluate("values()[8]===0")
        page.click("#b")
        page.select_option("#preset", "3")
        page.click("#a")
        assert page.evaluate("current().id===1 && previousSource===source && playing && !bypass")
        page.click("#play")
        assert not page.evaluate("playing")
        page.click("#stop")
        page.click("#loop")
        page.click("#play")
        until(page, "playing && loop && clock()>.02")
        page.evaluate("seekTo(track.duration-.6)")
        until(page, "clock()>track.duration-.8")
        until(page, "playing && clock()<1 && ctx.state==='running'", timeout=4000)
        page.click("#record")
        until(page, "take && take.bytes>65536")
        page.select_option("#preset", "0")
        page.wait_for_timeout(400)
        with page.expect_download() as recording:
            page.click("#record")
        length = check_wav(recording.value.path().read_bytes(), .35, 10)
        page.click("#record")
        until(page, "take && take.bytes>32768")
        with page.expect_download() as paused:
            page.click("#play")
        check_wav(paused.value.path().read_bytes(), .15, 10)
        until(page, "!playing && !take && ctx.state==='suspended'")
        page.click("#stop")
        with page.expect_download() as exported:
            page.click("#save")
        render = check_wav(exported.value.path().read_bytes(), 10, 10.2)
        with page.expect_download() as profile:
            page.click("#store")
        raw = profile.value.path().read_bytes()
        assert json.loads(raw)["format"] == "s47-fx-1"
        page.select_option("#preset", "5")
        page.locator("#settings").set_input_files({"name": "profile.json", "mimeType": "application/json", "buffer": raw})
        until(page, "current().id===0")
        page.locator("#file").set_input_files({"name": "oops.mp3", "mimeType": "audio/mpeg", "buffer": b"bad file"})
        until(page, "document.getElementById('status').classList.contains('error')")
        assert page.evaluate("track.duration<5")
        print(f"PASS local mono MP3 / real-time controls / A-B / repeat / seek / profile / live {length:.2f}s / rendered {render:.2f}s / errors")
        if mp3:
            page.locator("#file").set_input_files(str(Path(mp3).resolve()))
            until(page, "document.getElementById('status').textContent.startsWith('Klar.')")
            page.click("#play")
            page.evaluate("seekTo(track.duration*.54)")
            until(page, "playing && clock()>track.duration*.5 && energy>.003", timeout=9000)
            page.select_option("#preset", "1")
            page.wait_for_timeout(400)
            assert page.evaluate("playing && energy>.003")
            print("PASS supplied local file", page.evaluate("[track.numberOfChannels,track.duration,clock(),energy]"))
        assert not errors, errors
        browser.close()


if __name__ == "__main__":
    editor_contract()
    browser_test(sys.argv[1] if len(sys.argv)>1 else None)
