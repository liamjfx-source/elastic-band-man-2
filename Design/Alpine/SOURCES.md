# Zermatt | data, rights and provenance

Federal Office of Topography swisstopo. swissALTI3D 2 m. Swiss terrain resampled and combined with border elevation data.

produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved

The organisations in charge of the Copernicus programme by law or by delegation do not incur any liability for any use of the Copernicus WorldDEM-30.

Pass these notices and the Copernicus WorldDEM-30 licence obligations on to subsequent users. No provider endorses this project.

Map routes and town outlines © OpenStreetMap contributors, available under the Open Database License 1.0. https://www.openstreetmap.org/copyright and https://opendatacommons.org/licenses/odbl/1-0/ . The accompanying vector extract is distributed separately under the same licence.

## Terrain release 1

- [swisstopo free geodata terms](https://www.swisstopo.admin.ch/en/terms-of-use-free-geodata-and-geoservices). The Swiss source is a 380-file subset of the [public STAC collection](https://data.geo.admin.ch/api/stac/v0.9/collections/ch.swisstopo.swissalti3d). Every edition, download URL and SHA-256 is in `Art/Alpine/Data/swissalti3d.json`. No map tiles, commercial imagery or third-party game assets are included.
- [Copernicus DEM GLO-30](https://dataspace.copernicus.eu/explore-data/data-collections/copernicus-contributing-missions/collections-description/COP-DEM) fills the remaining border areas. [Licence, WorldDEM-30 articles 5–7](https://dataspace.copernicus.eu/sites/default/files/media/files/2025-06/copernicus_contributing_mission_data_access_v2_cop_dem_licenses.pdf). Save [N45 E007](https://copernicus-dem-30m.s3.amazonaws.com/Copernicus_DSM_COG_10_N45_00_E007_00_DEM/Copernicus_DSM_COG_10_N45_00_E007_00_DEM.tif) as `ref/cop45.tif` and [N46 E007](https://copernicus-dem-30m.s3.amazonaws.com/Copernicus_DSM_COG_10_N46_00_E007_00_DEM/Copernicus_DSM_COG_10_N46_00_E007_00_DEM.tif) as `ref/cop46.tif` in the external build cache. SHA-256 values are recorded in the height manifest. The mixed surface is a game approximation. A 150 m transition softens gaps across the change in vertical datum and resolution. The Swiss source uses LN02 and the border DSM uses EGM2008. No survey-grade vertical transformation is claimed.
- Keep all source and credit text when redistributing derived surfaces or views. Copy the credits to the game's attribution screen and credits file before publishing a playable build.

## Routes

[Geofabrik Switzerland PBF](https://download.geofabrik.de/europe/switzerland.html) from OpenStreetMap, snapshot 2026-12-23 21:21:27 UTC, SHA-256 `f49b99e01ce3153df243d66d84f948fe2dcedef98691dd68c9d68932415c60ca`. The latest download rotates. The versioned subset preserves the inputs required for this checkpoint. OpenStreetMap-derived geometry, way IDs, tags and relations are a separate ODbL 1.0 data set. Source access and credits must accompany any further distribution. Use on-screen credit “© OpenStreetMap contributors” linked to the copyright page. The cartographic lines are a selection for game planning and unsuitable for navigation. There is no guarantee of current operating status, direction, safety or completeness.

The builders, original art and game code remain separate from the route database. No real-world operator branding, reference photographs, Google map tiles or protected elevation services are part of this delivery.

## Railway woodland

The optional scenic data files `rail_woodland.json` and `rail_stand.json` use that same Geofabrik snapshot. The first contains clipped, buffered forest polygons. The second is a game-specific distribution of trees derived from those polygons and the rail trial surface. The two files and the machine-readable instance table in the scenic edition are available under ODbL 1.0, © OpenStreetMap contributors. The original procedural tree designs are separate. Retain the elevation notices above. See [the woodland build](WOODLAND.md) for the selection procedure.

## Findelbach location sheet

The [ODbL location extract](../../Art/Alpine/Data/findelbach.json) is from the same Swiss snapshot, © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Its metre offsets are relative to [hotel node 5467465952](https://www.openstreetmap.org/node/5467465952). The [separately named footprint](https://www.openstreetmap.org/way/295840016) is shown independently. The [station point](https://www.openstreetmap.org/node/3110648194) and lift points 240240207 and 240287130 are retained for comparison. [Sheet and rebuild](../../Art/Alpine/Preview/README.md#findelbach-and-southern-zermatt). Retain the elevation and map notices above. This reference has no effect on level placement.

## Railway setting study

Federal Office of Topography swisstopo. [swissBUILDINGS3D 3.0 Beta](https://www.swisstopo.admin.ch/en/landscape-model-swissbuildings3d-3-0-beta), 2020 FileGDB tiles 1348-11 and 1348-12. The product page links to the [free geodata terms](https://www.swisstopo.admin.ch/en/terms-of-use-free-geodata-and-geoservices). Reuse and processing require attribution, including on images and derived work. Use “Federal Office of Topography swisstopo” or “©swisstopo”. The generic STAC licence field reads “proprietary”. The product-specific terms govern use of this source.

The [manifest](../../Art/Alpine/Data/swiss_stations.json) lists the public source files and checksums. [Reconstruction instructions](STATION_SETTING.md) describe the geometric crop, reference dates and relationship to the separate OpenStreetMap extract. The generated 3D copy stays outside the repository and the playable project.

The [valley paths extract](../../Art/Alpine/Data/valley_paths.json) contains 792 ways from the same OpenStreetMap snapshot. © OpenStreetMap contributors, [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). Coordinates are centimetres east and north from the LV95 operating origin. Each record contains way ID, drawing class, area flag, bridge flag and coordinate pairs. The [study guide](STATION_SETTING.md) describes the surface fitting, illustrative planting and rendering.
