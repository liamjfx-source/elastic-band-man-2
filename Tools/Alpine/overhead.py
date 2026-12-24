"""Cartographic proof of the LV95 Landscape and extracted OSM network.

Derives hill shading numerically from elevations. No aerial photos, tiles,
proprietary trail artwork or native map imagery are used.
"""
import argparse
import json
from pathlib import Path
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.patheffects as fx
from matplotlib.collections import LineCollection, PolyCollection
from matplotlib.colors import LinearSegmentedColormap
import numpy as np
from scipy.ndimage import gaussian_filter
from route_guides import retired, usable

ORIGIN = (2614000., 1084340.)
DARK = '#10293e'
BRIGHT = '#ffca35'
SNOW = '#fafcfb'
PISTES = {'easy':'#0870ed', 'intermediate':'#d72743', 'advanced':'#0a1525',
          'freeride':'#e48406', 'link':'#429ca8'}


def relief(height):
    """Compute multi-scale directional hill shade from the game vertices, top = north."""
    z = height[::2, ::2].astype('f')
    shade = 0
    for sigma, weight in ((0., .45), (2., .25), (9., .30)):
        dy, dx = np.gradient(gaussian_filter(z, sigma), 10.)
        shade += weight * (.62+.58*dx+.53*dy)/np.sqrt(1+dx*dx+dy*dy)
    palette = LinearSegmentedColormap.from_list('High Ridge',
        ['#688b78','#8aab8d','#a5c1ab','#c4d5c6','#d9e2e1','#e4eff6','#f7fbff','#fdfcfb'])
    rgb = palette(np.clip((z-1410.)/2050., 0., 1.))[:, :, :3].astype('f')
    sh = np.clip(.56+shade*.59,.23,1.13)[:, :, None]
    return np.clip(rgb*sh+np.clip(.9-sh,0.,1.)*np.array([.03,.105,.21],dtype='f'),0.,1.)


def groups(data):
    bins = defaultdict(list)
    ids = {s: {w for kind,w,role in v if kind=='w' and not role}
           for s,t,v in data["relations"] if s in (12267970,14616807)}
    for i,t,pts in data["lines"]+data["context"]:
        if retired(t): continue
        k = None
        if i in ids[12267970]: k='rack'
        elif i in ids[14616807]: k='valley'
        elif usable(t) or t.get("railway")=='funicular':
            k='cabin' if t.get("aerialway","funicular") in {'cable_car','gondola','mixed_lift','funicular'} else 'chair'
        elif t.get("piste:type")=='downhill': k=t['piste:difficulty']
        elif t.get("piste:type")=='connection': k='link'
        elif t.get("railway")=='tram': k='tram'
        elif 'building' in t: k='buildings'
        elif t.get('waterway') in ('river','stream'): k='water'
        elif t.get('highway') in ('residential','pedestrian','living_street','tertiary'): k='street'
        if k: bins[k].append((np.array(pts)-ORIGIN)/1000.)
    return bins


def render(heights, data, out, dpi=160):
    bins = groups(data)
    fig=plt.figure(figsize=(16,17.8),facecolor=DARK)
    ax=fig.add_axes([0,.12/17.8+1/17.8,1,16/17.8])
    ax.set_xlim(.35,17.55);ax.set_ylim(.9,18.1);ax.set_aspect('equal');ax.axis('off')
    ax.imshow(relief(heights),extent=(-.005,20.165,-.005,20.165),origin='upper',rasterized=True)
    def paths(key,color,width,z,ls='solid'):
        ax.add_collection(LineCollection(bins[key],colors=color,linewidths=width,linestyles=ls,
                          capstyle='round',joinstyle='round',zorder=z))
    paths('water','#48b4e1',1.25,1)
    paths('street','#faf4cd',.85,1)
    ax.add_collection(PolyCollection(bins['buildings'],facecolors='#495258',linewidths=0,zorder=2))
    for key,col in PISTES.items():
        paths(key,'#ffffffdf',3.2,3)
        paths(key,col,1.72,4,(0,(3,2)) if key in ('freeride','link') else 'solid')
    for key in ['cabin','chair']:
        paths(key,SNOW,2.8,5)
        paths(key,'#5c3184',1.65,6,'solid' if key=='cabin' else (0,(2,2)))
        xy=np.array([a for pts in bins[key] for a in (pts[0],pts[-1])])
        ax.scatter(*xy.T,s=18,facecolor='#5c3184',edgecolor='white',linewidth=.8,zorder=8)
    paths('valley',DARK,4.7,6)
    paths('valley','#39e6d3',2.4,7)
    paths('rack',DARK,5.3,6)
    paths('rack',BRIGHT,2.85,7)
    paths('tram',DARK,1.0,7)
    def label(x,y,tx,ty,name,how='left',kind='lift',size=11):
        col={'rail':BRIGHT,'valley':'#39e6d3','peak':SNOW,'town':SNOW}.get(kind,'#633c89')
        major=kind in ('town','peak','rail','valley')
        ax.plot([x,tx],[y,ty],lw=1 if major else .8,color=DARK,zorder=9,
                path_effects=[fx.Stroke(linewidth=2.8,foreground='#f9ffffdf'),fx.Normal()])
        ax.scatter(x,y,s=52 if major else 23,marker='^' if kind=='peak' else 'o',
                   facecolor=col,edgecolor=DARK,linewidth=1.4,zorder=10)
        box=dict(boxstyle='round,pad=.32',fc=DARK if major else '#fffffff2',ec='none')
        ax.text(tx,ty,name,va='center',ha=how,weight='bold',color=col if major else DARK,
                fontsize=size,bbox=box,zorder=11)
    label(11.992,17.454,12.6,17.45,'TÄSCH  /  VALLEY RAIL',kind='valley')
    label(10.04,12.62,9.18,13.5,'ZERMATT  1,605 m','right','town',15)
    label(10.03,11.05,9.08,11.11,'Findelbach','right','rail')
    label(10.46,10.52,10.82,10.7,'Riffelalp',kind='rail')
    label(10.52,9.19,9.78,9.13,'Riffelberg','right','rail',12)
    label(11.32,8.26,10.71,7.48,'Rotenboden','right','rail')
    label(12.62,8.14,13.2,7.42,'GORNERGRAT  3,089 m',kind='rail',size=12)
    label(3.048,7.334,2.85,7.91,'MATTERHORN  4,478 m','center','peak',13)
    label(8.54,3.13,9.19,3.12,'KLEIN MATTERHORN','left','peak',12)
    label(6.86,2.72,5.94,2.52,'Testa Grigia','right')
    label(7.95,6.80,8.78,6.27,'Trockener Steg')
    label(6.60,4.49,5.99,4.35,'Furggsattel','right')
    label(7.07,8.58,6.4,8.03,'Furgg','right')
    label(6.95,9.09,5.73,9.54,'Schwarzsee','right')
    label(6.18,8.76,5.51,8.78,'Hirli','right')
    label(8.74,10.14,7.72,10.71,'Furi','right')
    label(11.66,11.92,11.19,11.48,'Sunnegga','right')
    label(11.51,12.89,11.32,13.59,'Patrullarve','right')
    label(13.15,14.02,13.74,14.37,'Kumme')
    label(12.92,11.89,14.20,11.68,'Blauherd')
    label(13.78,12.38,14.34,12.77,'Rothorn')
    label(13.06,10.98,13.86,10.84,'Gant')
    label(14.16,8.77,14.67,9.3,'Hohtälli')
    label(14.87,8.54,15.23,8.31,'Rote Nase')
    label(12.08,8.45,12.81,9.17,'Gifthittli')
    # Fixed paper-space legend in the north-west area, away from the pistes.
    from matplotlib.patches import FancyBboxPatch
    rect=FancyBboxPatch((1.27,12.26),5.31,5.22,boxstyle='round,pad=.08,rounding_size=.12',
                        facecolor='#10293ef5',edgecolor='none',zorder=12)
    ax.add_patch(rect)
    def word(x,y,t,sz=11,col=SNOW,bold=False):
        ax.text(x,y,t,color=col,fontsize=sz,va='center',weight='bold' if bold else 'normal',zorder=15)
    word(1.63,17,'SKI REGION    /    PLAN 01',12,'#91dcdb',True)
    word(1.63,16.38,'Zermatt',32,SNOW,True)
    for i,(title,color,style) in enumerate([('Gornergrat Bahn  ·  R48',BRIGHT,'-'),
            ('Valley rail  ·  Glacier Express segment','#39e6d3','-'),('Cabin lift or funicular','#cfacf7','-'),
            ('Chair or surface lift','#cfacf7',':'),('Easy piste','#4b9efd','-'),
            ('Intermediate piste','#ff566f','-'),('Advanced piste','#091627','-'),
            ('Freeride route','#f9ac37','--'),('Ski connection','#62becc','--')]):
        y=15.75-.384*i
        ax.plot([1.67,2.22],[y,y],lw=4.7,color='white',zorder=13,solid_capstyle='round')
        ax.plot([1.67,2.22],[y,y],lw=2.8,color=color,ls=style,zorder=14,solid_capstyle='round')
        word(2.48,y,title,10.7)
    word(16.14,17.52,'N',13,DARK,True)
    ax.annotate('',(16.23,17.32),(16.23,16.53),arrowprops={'arrowstyle':'-|>','lw':2.7,'color':DARK})
    ax.plot([13.8,15.8],[2.51,2.51],color=SNOW,lw=7)
    ax.plot([13.8,14.8],[2.51,2.51],color=DARK,lw=6)
    for x,s in [(13.8,'0'),(14.8,'1'),(15.8,'2 km')]:
        ax.text(x,2.23,s,weight='bold',fontsize=11,ha='center',color=DARK,
                path_effects=[fx.withStroke(linewidth=3,foreground='white')])
    fig.text(.024,.975,'ELASTIC BAND MAN V2     /     ZERMATT     +     GORNERGRAT',color=SNOW,fontsize=13,weight='bold')
    fig.text(.975,.975,'OVERHEAD STUDY     /     NORTH UP     /     LV95',ha='right',color='#a0dedc',fontsize=12,weight='bold')
    fig.text(.025,.045,'Game planning only   •   Mapped paths are untested in Unreal. Lift and piste coverage may be incomplete. Unsuitable for navigation.',fontsize=11,color=SNOW,weight='bold')
    fig.text(.025,.030,'Ground   Federal Office of Topography swisstopo  +  modified Copernicus DEM.    Routes   © OpenStreetMap contributors, ODbL 1.0 via Geofabrik  ·  openstreetmap.org/copyright  ·  23 Dec 2026',fontsize=9,color='#c4dbdf')
    fig.text(.025,.017,'produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved',fontsize=7.8,color='#c4dbdf')
    fig.text(.025,.005,'The organisations in charge of the Copernicus programme by law or by delegation do not incur any liability for any use of the Copernicus WorldDEM-30.',fontsize=7.8,color='#c4dbdf')
    out.parent.mkdir(parents=True,exist_ok=True)
    for ext in ('png','pdf'):
        fig.savefig(out.with_suffix('.'+ext),dpi=dpi,metadata={'CreationDate':None} if ext=='pdf' else {})
    plt.close(fig)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('elevations',type=Path)
    cli.add_argument('tracks',type=Path)
    cli.add_argument('output_stem',type=Path)
    cli.add_argument('--dpi',type=int,default=160)
    a=cli.parse_args()
    render(np.load(a.elevations),json.loads(a.tracks.read_bytes()),a.output_stem,a.dpi)
