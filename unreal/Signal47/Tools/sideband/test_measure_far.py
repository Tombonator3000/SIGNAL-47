"""CLI regression check using generated signals in a disposable project."""
import contextlib
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import wave
from unittest.mock import patch

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import measure_far


def main():
    M = measure_far.M
    with tempfile.TemporaryDirectory() as tmp, patch.object(measure_far, 'PROJECT', tmp):
        root=Path(tmp)
        content=root/'Content'
        music=content/'Audio/Raw/media/music'
        stem=music/'stems'
        stem.mkdir(parents=True)
        target=root/'Source/Signal47/Private/S47SidebandTrim.inl'
        target.parent.mkdir(parents=True)
        target.write_text('KEEP')
        def cli(*args, fail=None):
            with contextlib.redirect_stdout(io.StringIO()) as stream:
                sys.argv=['measure_far.py','--content',str(content),*args]
                try:
                    measure_far.main()
                except SystemExit as e:
                    assert fail and fail in str(e) and e.code != 0, (fail,str(e))
                    assert target.read_text()=='KEEP'
                    return
                assert fail is None
                return stream.getvalue()
        def tone(file, secs, rate, ch, width=2):
            with wave.open(str(file),'wb') as out:
                out.setparams((ch,width,rate,0,'NONE','not compressed'))
                t=np.arange(rate)/rate
                signal=(5000*np.sin(2*np.pi*430*t)).astype('<i2')
                out.writeframes(signal.repeat(ch).tobytes()*secs)
        def selected():
            return [Path(path) for path in measure_far.staged(str(content))]
        (stem/'ghost.ogg').write_bytes(b'no')
        stash=content/'Audio/RawPcm/media/music'
        stash.mkdir(parents=True)
        tone(stash/'ghost.wav',41,8000,1)
        cli('--write',fail='no staged music under')
        alias = music/'alias.wav'
        alias.symlink_to(stash/'ghost.wav')
        cli('--write', fail='symbolic link')
        alias.unlink()
        linked = root/'linked'
        linked.symlink_to(content, target_is_directory=True)
        try:
            measure_far.staged(linked)
            raise AssertionError('linked source accepted')
        except ValueError:
            pass
        alias_dir = root/'destination'
        alias_dir.symlink_to(target.parent, target_is_directory=True)
        for name in (alias, alias_dir / target.name):
            if name == alias:
                alias.symlink_to(target)
            try:
                measure_far.write_table(name, [('x', 1)], None)
                raise AssertionError('linked output accepted')
            except ValueError:
                assert target.read_text() == 'KEEP'
        alias.unlink()
        snapshot = measure_far.table_state(target)
        target.write_text('manual changes')
        try:
            measure_far.write_table(target, [('x', 1)], snapshot)
            raise AssertionError('overwrote a concurrent edit')
        except ValueError:
            assert target.read_text() == 'manual changes'
        target.write_text('KEEP')
        short=music/'short.wav'
        tone(short,1,8000,1)
        cli('--write',fail='at least 40')
        wav=music/'s47_cold_dish.wav'
        ogg=wav.with_suffix('.ogg')
        tone(wav,40,44100,2)
        assert selected()==[wav,short]
        pcm=measure_far.passage(str(wav))
        assert np.array_equal(pcm,measure_far.D.load(str(wav),16.,24.))
        result=M.encode_one(str(content),'music/s47_cold_dish',6,False)
        assert result[1]=='encoded',result
        base=1700000000000000000
        os.utime(ogg,ns=(base,base))
        for dt, file in ((-1000000000,ogg),(0,ogg),(999999999,ogg),(1000000000,wav)):
            os.utime(wav,ns=(base,base+dt))
            assert selected()==[file,short]
        wav.unlink()
        assert selected()==[ogg,short]
        signal=measure_far.passage(str(ogg))
        assert signal.shape==pcm.shape and np.mean((signal-pcm)**2)<.01*np.mean(pcm**2)
        good=ogg.read_bytes()
        for bad in (b'bad',good[:-29]):
            ogg.write_bytes(bad)
            cli('--write',fail=ogg.name)
        ogg.write_bytes(good)
        other=music/'bad.wav'
        for ch,width in ((1,1),(3,2)):
            tone(other,1,8000,ch,width)
            cli('--write',fail='PCM16')
        tone(other,1,8000,1)
        other.write_bytes(other.read_bytes()[:-7])
        cli('--write',fail='truncated WAVE')
        other.rename(wav)
        os.utime(wav,ns=(base+2000000000,base+2000000000))
        os.utime(ogg,ns=(base,base))
        cli('--write',fail='truncated WAVE')
        wav.unlink()
        line=cli()
        assert target.read_text()=='KEEP' and len(line.splitlines())==1 and 'trim -10.0 dB' in line and '[as heard]' in line
        written=cli('--write')
        assert written==line+'S47 sideband: 1 rows in '+str(target)+'\n'
        assert target.read_text().splitlines()[1:]==['{ TEXT("s47_cold_dish"), -10.0 },']
        print('PASS synthetic PCM16, Vorbis q6, timestamp order, isolation, error and dry/write checks')
if __name__=='__main__':
    if not __debug__:
        sys.exit('requires assertions')
    main()
