"""Semantic furnishing zones. No asset paths or assumed mesh dimensions.

All values inside the allocator are room metres. Limits describe empty space,
never an asset. The role schedule is inert until the native owner has measured
the actual local meshes, resolved their pivots/facings and cleared the site.
"""
from math import sin,cos,radians,hypot

# Ordered by priority within each role. The first three hero roles occupy
# different parts of the shop rather than a single furniture row.
SCENES={
    'M0053':('spool_stock','brass_bench','material_samples','window_thread','tools','reading'),
    'M0628':('paper_rack','fold_table','wing_samples','window_paper','fold_supplies','reading'),
    'M0446':('print_rack','press_bench','type_samples','window_type','proofs','reading'),
    'M0823':('parts_drawers','clock_bench','bell_samples','window_clocks','timepieces','reading'),
    'M1011':('cloth_stock','cutting_table','sail_samples','window_sails','harbour_stock','reading'),
    'M1204':('lens_cabinet','optics_bench','bead_samples','window_sky','star_charts','reading'),
}
ROLES={
    'spool_stock':'Stocked metal rack for coloured thread coils',
    'brass_bench':'Modern work table with winding tools',
    'material_samples':'Low table with reels and wire cards',
    'window_thread':'Low thread sampler in timber or bronze',
    'tools':'Narrow tool storage rack',
    'paper_rack':'Stepped print rack with loose sheets and gliders',
    'fold_table':'Broad craft table with folded paper',
    'wing_samples':'Origami sample table or display counter',
    'window_paper':'Low stationery display with paper stacks',
    'fold_supplies':'Stocked flat-file or paper storage rack',
    'print_rack':'Front-facing print rack with posters',
    'press_bench':'Table or workshop counter for binding and proofs',
    'type_samples':'Low print rack with illustrated cards',
    'window_type':'Newspaper and print window assortment',
    'proofs':'Additional print rack for type specimen books',
    'parts_drawers':'Restoration drawers or stocked small-parts rack',
    'clock_bench':'Watchmakers work table and lamp',
    'bell_samples':'Low counter with bells or instruments',
    'window_clocks':'Small timepiece display in the window',
    'timepieces':'Clock repair parts rack',
    'cloth_stock':'Sailcloth storage with rolled fabric',
    'cutting_table':'Long table with folded sailcloth',
    'sail_samples':'Textile colour sample display table',
    'window_sails':'Low maritime display with fabric and rope',
    'harbour_stock':'Rope, line or fabric storage',
    'lens_cabinet':'Laboratory sample storage or lens cabinet',
    'optics_bench':'Lab bench with an optical instrument',
    'bead_samples':'Low counter with glass samples',
    'window_sky':'Star charts and telescope display',
    'star_charts':'Map and chart print rack',
    'reading':'Single armchair with optional table lamp and low side table',
}


def original(b):
    """Occupied rectangles from P02 architecture.open_room, including trim."""
    d,w=b['depth']/2,b['width']/2
    v=b['variant']%4
    if v==0:
        return [(.43*d,-.36*w,.61,min(.73*w,4.4)*.5+.085),
                (-.36*d,.61*w,.45,1.72),(-d+.94,-w+.96,.37,.37)]
    if v==1:
        return [(-.31*d,-.55*w,.43,1.66),(.55*d,.33*w,.43,2.065),
                *[(-.55*d,s*.48*w,.60,.60) for s in (-1,1)]]
    if v==2:
        return [(-.51*d,s*.64*w,.93,1.19) for s in (-1,1)]+[(d*.65,0,.38,.38)]
    return [(-.16*d,s*.67*w,max(.49*d,1.88),.405) for s in (-1,1)]+[(.61*d,0,.61,1.89)]


def schedule(b,meta,roles,case=False):
    d,w=b['depth']/2,b['width']/2
    occupied=original(b)
    slots=[]
    def offer(role,x,y,front,width,depth,height):
        if not role:
            return
        hx,hy=(depth/2,width/2) if front%180==0 else (width/2,depth/2)
        # Leave the entire 3.2 m doorway extrusion free plus 40 cm per side.
        # The 2.10 m wall setback includes the 26 cm shell and display depth.
        if abs(y)-hy < 2.0 or abs(x)+hx>d-2.10 or abs(y)+hy>w-2.10:
            return
        for u,v,dx,dy in occupied:
            if hypot(max(0,abs(x-u)-hx-dx),max(0,abs(y-v)-hy-dy))<1.41:
                return
        occupied.append((x,y,hx,hy))
        angle=radians(b['yaw'])
        px=b['at'][0]+x*cos(angle)-y*sin(angle)
        py=b['at'][1]+x*sin(angle)+y*cos(angle)
        a=radians(meta['yaw'])
        u,v,z=meta['origin_cm']
        anchor=(u+100*(px*cos(a)-py*sin(a)),v+100*(px*sin(a)+py*cos(a)),z+5.)
        slots.append(dict(slot=b['id']+'_'+str(len(slots)+1),role=role,
                          room_xy_m=[round(x,5),round(y,5)],room_front=front,
                          centre_bottom_cm=[round(k,3) for k in anchor],
                          front_world_yaw=round((meta['yaw']+b['yaw']+front)%360,5),
                          max_depth_width_height_cm=[round(t*100) for t in (depth,width,height)]))
    if case:
        stock,work,small,window,extra,seat=roles
        offer(stock, .49*d, .625*w,-90,3.10,1.12,2.16)
        offer(work, -.419*d,-.565*w,90,2.67,1.14,1.33)
        offer(small,.048*d, .427*w,180,1.64,1.12,1.36)
        offer(window,-d+2.81,.636*w,0,2.33,.893,1.09)
        offer(extra,.53*d,-w+2.944,90,2.37,.977,2.13)
        offer(seat,-.026*d,-.475*w,90,1.78,1.22,1.56)
    else:
        # Reuse only the two curated roles, once each. Try the opposite
        # side when an existing table or the accessible spine occupies a slot.
        for j,(role,size) in enumerate(roles):
            for x,y in ((.42,.59),(-.49,-.51),(.36,-.59),(-.44,.54),(.06,.61),(-.05,-.62)):
                n=len(slots)
                offer(role,(x if j==0 else -x)*d,y*w,-90 if y>0 else 90,*size)
                if len(slots)>n:
                    break
    return slots

