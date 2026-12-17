"""Bake an image, GIF or video excerpt for a settings row. Requires ffmpeg."""
import argparse, hashlib, subprocess
from pathlib import Path
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("row",type=int,choices=range(20),help="Landing previews use 5 for hero, 6 for stop and 19 for roll")
parser.add_argument("source",type=Path)
parser.add_argument("--start",type=float,default=0)
parser.add_argument("--seconds",type=float,default=3)
framing=parser.add_mutually_exclusive_group()
framing.add_argument("--hero-landing",action="store_true",help="Follow the landing in Air-Time-Hero-Pose.mp4")
framing.add_argument("--zoom",action="store_true",help="Crop the outer HUD from gameplay")
args=parser.parse_args()
base=Path(__file__).resolve().parent
if args.hero_landing:
    # Keep the impact and held pose, looping before the character stands.
    args.start,args.seconds=1.25,3.33
w,h,fps=320,180,12
frames=max(1,min(60,round(args.seconds*fps)))
crop="crop=iw*0.56:ih*0.56," if args.zoom else ""
if args.hero_landing:
    # Pan down smoothly as the camera levels out. Settle before the dust clears.
    crop="crop=1280:720:380:'170*(1-cos(PI*clip((t-0.45)/1.25,0,1)))',"
pixels=subprocess.check_output(["ffmpeg","-v","error","-ss",str(args.start),"-i",str(args.source),
    "-vf",f"fps={fps}:round=up,{crop}scale={w}:{h}:force_original_aspect_ratio=increase,crop={w}:{h}",
    "-frames:v",str(frames),"-pix_fmt","rgba","-f","rawvideo","-"])
size=w*h*4
if not pixels or len(pixels)%size: raise ValueError("Missing or incomplete frame")
out=base/'assets'/f'preview-{args.row}.bin'
out.write_bytes(hashlib.sha256(pixels).digest()[:8]+pixels)
print(out,len(pixels)//size,"frames")
(base/'previews.rc').write_text(''.join(f'{300+i} RCDATA "assets/preview-{i}.bin"\n' for i in range(20) if (base/f'assets/preview-{i}.bin').exists()))
