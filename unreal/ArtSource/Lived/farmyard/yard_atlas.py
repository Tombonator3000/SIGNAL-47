"""The print atlas of the farm's dressing (T_Yard_Print_BC, 1024 px): cells in pixels from the top left, shared by yard_tex.py
(which paints them) and build_farmyard.py (which reads their UVs). No dependencies."""
N=1024
CELLS={
 'calendar':(0,0,320,512),'paper':(0,512,320,1024),
 'photo_family':(320,0,576,192),'photo_wedding':(576,0,768,256),'photo_land':(768,0,1024,192),
 'sack':(320,256,704,768),'cap_red':(704,256,864,352),'cap_green':(864,256,1024,352),
 'plate':(704,352,960,480),'poster':(704,480,1024,896),'diesel':(320,768,704,896),'farmuse':(320,896,704,1024),
 'photo_boy':(704,896,864,1024),'drawing':(864,896,1024,1024)}
def uv(name,inset=1.5):
    """Bottom-left, bottom-right, top-right, top-left in UV (v up)."""
    x0,y0,x1,y1=CELLS[name];x0+=inset;y0+=inset;x1-=inset;y1-=inset
    return [(x0/N,1-y1/N),(x1/N,1-y1/N),(x1/N,1-y0/N),(x0/N,1-y0/N)]
