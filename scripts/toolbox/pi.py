#!/usr/bin/env python3
"""In the tool box: a card in an emulated Raspberry Pi 3 Model B, until its monitor shows what the card says it should.

  pi.py SYSTEM [--word WORD] [--size WxH] [--seconds N] [--starts N] [--expect WORD]

It does what the firmware of a real Pi does: takes the program or the kernel, and the words for it, from the card. The card itself stays as it
was built: what the Pi writes goes into a layer over it. Then it looks at the monitor and compares all of it with the picture that src/egg.c draws on this computer.
--word writes another word onto the card first, as a person would do. --starts 2: power off and on again, with the same card.
--expect: compare with this word although the card has another one, to see that the comparison can fail.
--name: the folder in /work/run, if it is not that of the system: then several can run at once.
Ends with 0 if every pixel was right. The last look is /work/run/SYSTEM/shown.png, the log of the serial port is next to it."""
import argparse, json, pathlib, re, shutil, socket, subprocess, sys, time
from PIL import Image

a = argparse.ArgumentParser()
a.add_argument("system", choices=["full-linux", "small-linux", "bare-metal"])
a.add_argument("--word")
a.add_argument("--expect")
a.add_argument("--size", default="1280x720")
a.add_argument("--seconds", type=int, default=600)
a.add_argument("--starts", type=int, default=1)
a.add_argument("--name")
a = a.parse_args()
width, height = map(int, a.size.split("x"))
out = pathlib.Path("/work/out") / f"{a.system}.img"
at = pathlib.Path("/work/run") / (a.name or a.system)
if at.exists(): shutil.rmtree(at)
at.mkdir(parents=True)
card, boot = at / "card.qcow2", at / "boot.img"                # a thin layer over the built card: only what the Pi writes is in it
size = 1 << (out.stat().st_size - 1).bit_length()               # QEMU's card slot takes powers of 2 only


def tool(*command): return subprocess.run([str(c) for c in command], check=True, capture_output=True, text=True).stdout


tool("qemu-img", "create", "-q", "-f", "qcow2", "-b", out, "-F", "raw", card, size)
first = json.loads(tool("sfdisk", "-J", out))["partitiontable"]["partitions"][0]
offset, length = first["start"] * 512, first["size"] * 512


def read_boot():                                                # the first partition, as it is on the card now
    tool("qemu-img", "convert", "-O", "raw", "json:" + json.dumps({"driver": "raw", "offset": offset, "size": length,
         "file": {"driver": "qcow2", "file": {"driver": "file", "filename": str(card)}}}), boot)


def write_boot(name):                                           # puts a file there, and brings the blocks that changed back onto the card
    shutil.copyfile(boot, at / "before.img")
    tool("mcopy", "-o", "-i", boot, at / name, f"::{name}")
    n, commands = 65536, []
    with open(at / "before.img", "rb") as before, open(boot, "rb") as after:
        for i, (old, new) in enumerate(zip(iter(lambda: before.read(n), b""), iter(lambda: after.read(n), b""))):
            if old == new: continue
            block = at / f"block-{i}"
            block.write_bytes(new)
            commands += ["-c", f"write -q -s {block} {offset + i * n} {len(new)}"]
    tool("qemu-io", "-f", "qcow2", *commands, card)
    (at / "before.img").unlink()


def get(name):
    tool("mcopy", "-n", "-o", "-i", boot, f"::{name}", at / name)
    return at / name


def words(): return get("cmdline.txt").read_text().rstrip("\r\n")


def picture(stage, word):
    ppm = subprocess.run(["/work/egg/egg-test", "picture", str(width), str(height), str(stage), word], check=True, capture_output=True).stdout
    (at / "want.ppm").write_bytes(ppm)
    return Image.open(at / "want.ppm").convert("RGB").tobytes()


read_boot()
if a.word:
    line, n = re.subn(r"\bword=\S*", f"word={a.word}", words())
    if n != 1: sys.exit(f"cmdline.txt has {n} words for the egg, not 1")
    (at / "cmdline.txt").write_text(line + (" " if a.system == "bare-metal" else "\n"))
    write_boot("cmdline.txt")


def start(n):
    read_boot()
    line = words()
    own = re.findall(r"\bword=(\S*)", line)[-1]
    word = a.expect or own
    other = picture(2, own)                                     # the same as the third one below, except with --expect
    want = [picture(s, word) for s in range(3)]
    qmp = at / "qmp.sock"
    qmp.unlink(missing_ok=True)
    pi = ["qemu-system-aarch64", "-M", "raspi3b", "-display", "none", "-net", "none", "-no-reboot", "-qmp", f"unix:{qmp},server=on,wait=off",
          "-drive", f"if=sd,format=qcow2,file={card},cache=unsafe", "-serial", f"file:{at}/serial-{n}.log", "-serial", f"file:{at}/serial-{n}-mini.log",
          "-global", f"bcm2835-fb.xres={width}", "-global", f"bcm2835-fb.yres={height}", "-global", "bcm2835-fb.pixo=0"]
    if a.system != "bare-metal":
        # The emulator is not the board: what QEMU needs and a real Pi must not have
        serial = "ttyAMA1" if a.system == "full-linux" else "ttyS0"       # their kernels have other names for it. More than one, and it hangs
        line = line.replace("console=serial0,", f"console={serial},")
        line += (" ignore_loglevel dwc_otg.fiq_fsm_enable=0 dwc_otg.lpm_enable=0"                             # the log goes to the serial port only; USB without fast interrupts
                 f" bcm2708_fb.fbwidth={width} bcm2708_fb.fbheight={height} bcm2708_fb.fbdepth=32 bcm2708_fb.fbswap=1")      # says the firmware
        tree = get("bcm2710-rpi-3-b.dtb")                       # it lacks half of the power controller, and resets the Pi when Linux asks for it
        tool("fdtput", "-t", "s", tree, tool("fdtget", tree, "/__symbols__", "pm").strip(), "status", "disabled")
        pi += ["-dtb", tree]
    if a.system == "full-linux":
        line += " systemd.default_device_timeout_sec=900 systemd.journald.forward_to_console=1"
        pi += ["-initrd", get("initramfs8")]
    config = get("config.txt").read_text()
    kernel = next((k for k in re.findall(r"^kernel=(\S+)", config, re.M) if "8" in k), "kernel8.img")
    pi += ["-kernel", get(kernel), "-append", line]
    begin = time.monotonic()
    with open(at / f"qemu-{n}.log", "w") as log: qemu = subprocess.Popen(pi, stdout=log, stderr=log)
    try:
        while True:
            try:
                s = socket.socket(socket.AF_UNIX); s.connect(str(qmp)); break
            except OSError:
                if qemu.poll() is not None: sys.exit(f"QEMU ended: {(at / f'qemu-{n}.log').read_text()}")
                time.sleep(0.05)
        f = s.makefile("rw"); f.readline()

        def ask(command, **arguments):
            try: f.write(json.dumps({"execute": command, "arguments": arguments}) + "\n"); f.flush()
            except OSError: pass
            while True:
                try: answer = f.readline()
                except OSError: answer = ""
                if not answer: sys.exit(f"{a.system}: the Pi switched itself off after {time.monotonic() - begin:.0f} s, see {at}")
                answer = json.loads(answer)
                if "error" in answer: sys.exit(answer["error"]["desc"])
                if "return" in answer: return answer["return"]

        ask("qmp_capabilities")
        seen = {}
        wrong = False
        while 2 not in seen and not wrong and time.monotonic() - begin < a.seconds:
            ask("stop"); ask("screendump", filename=str(at / "look.ppm")); ask("cont")       # else half of one and half of the next picture
            look = Image.open(at / "look.ppm").convert("RGB")
            if look.size == (width, height):
                for stage in range(3):
                    if look.tobytes() == want[stage]: seen.setdefault(stage, time.monotonic() - begin)
                wrong = 2 not in seen and look.tobytes() == other
            time.sleep(0.2)
        look.save(at / "shown.png")
        names = ["the egg", "the crack", f"the chick and {word}"]
        found = ", ".join(f"{names[s]} at {t:.0f} s" for s, t in sorted(seen.items())) or "nothing of the egg"
        if wrong: found += f", then the chick and {own}, not {word}"
        ok = 2 in seen
        print(f"{'ok' if ok else 'FAILED'}: {a.system}, start {n}, {a.size}, emulated Raspberry Pi 3: {found}", flush=True)
        return ok
    finally:
        qemu.kill(); qemu.wait()                                # as pulling the plug: a card has to live with that


sys.exit(0 if all(start(n) for n in range(1, a.starts + 1)) else 1)
