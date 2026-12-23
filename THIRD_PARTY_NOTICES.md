# Third party notices

What xmesh links, fetches or runs. Each keeps its own license.

## Linked
| Library | Use | License |
| ------- | --- | ------- |
| [libutils](https://github.com/TsukiNi22/libutils) | arguments, errors | MIT |
| [libx](https://github.com/TsukiNi22/libx) | settings, pairing, web server, theme | MIT |
| [nlohmann/json](https://github.com/nlohmann/json) | JSON (through libx) | MIT |
| [OpenSSL](https://www.openssl.org) | compute link and digest of uploads (through libx) | Apache-2.0 |
| [Qt 6](https://www.qt.io), optional | window | LGPL-3.0 |
| [OpenCV](https://opencv.org), optional | markers and masks | Apache-2.0 |

## Android app
| Library | Use | Terms |
| ------- | --- | ----- |
| [ARCore SDK](https://github.com/google-ar/arcore-android-sdk) | room walk | Apache-2.0 and [ARCore Additional Terms of Service](https://developers.google.com/ar/develop/terms) |

It is fetched by `android/fetch_arcore.sh`, not part of this repository. Room walks use Google Play Services for AR, under [Google's Privacy Policy](https://policies.google.com/privacy).

## Run as separate programs
Not bundled: installed by the user, called by xmesh.

| Program | Use | License |
| ------- | --- | ------- |
| [COLMAP](https://colmap.github.io) | camera poses, dense cloud | BSD-3-Clause |
| [OpenMVS](https://github.com/cdcseacave/openMVS) | mesh and texture | AGPL-3.0 |
| [AliceVision](https://alicevision.org) | other engine | MPL-2.0 |
| [FFmpeg](https://ffmpeg.org) | videos, cameras | LGPL-2.1 or later (GPL by build) |
| [Brush](https://github.com/ArthurBrussee/brush) | gaussian splats | Apache-2.0 |
