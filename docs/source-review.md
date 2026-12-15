# Source Provenance & Review

## Original files

- Source archive: `20261105_elevator.zip` from the project archive supplied by the team.
- SHA-256: `bdfd2855840fc3a012e78ab222e156a375adc4b9f888331c0f6be5756254a995`
- Reference presentation: user-confirmed 27-slide reconstructed final presentation (2026.11.09), and its exported `2026-11_STM32_3Floor_Elevator_Technical_Document.pdf`.
- Source archive is the available project version; identity with the firmware binary used on the presentation day is not independently established.
- All 148 selected original files are byte-identical, including project metadata, `Core`, `Drivers`, `.ioc`, linker scripts and Python source. See `docs/results/source-sha256.txt`. `.gitattributes` disables Git text conversion to preserve bytes.

## Exclusions and additions

Excluded: Debug build outputs, Python bytecode/cache, auxiliary `녹음 2026-11-06 174713.mp4`, alternate presentations, instructor materials and full presentation recording. Original presentation/PDF remain separate, unmodified, for Notion. Original demonstration MP4 is separate because it exceeds 100 MiB; published as a Release asset at `v1.0.0`.

Added: README, docs, tests (December review), `.gitignore`, `.gitattributes`, `pc_app/requirements.txt`. Hardware images extracted from final presentation (`image2.jpg`, `image3.jpg`) and rotated using EXIF orientation with metadata removed; GUI image copied from `image16.jpeg`. They are illustrative presentation-derived images, not newly captured hardware verification.

## Media manifest

Original external demonstration MP4: `STM32 기반 스마트 엘리베이터 제어 시스템  프로젝트 동작 시연.mp4`  
Prepared release filename: `elevator-demo.mp4`  
Bytes: 112297073  
SHA-256: `0e54175313ffd6509736391ad41a5482b2057cddd87ce999d1719c5ec22a6795`  
No re-encoding or editing.

Published Release asset: [elevator-demo.mp4](https://github.com/jaekyung-song/stm32-3floor-elevator/releases/download/v1.0.0/elevator-demo.mp4). On 2026-12-15, the GitHub Release API reported the same byte count and SHA-256 digest as the original media manifest.

## Attribution / publication

The 2-person presentation assigns input and control to the teammate and output and communication to the portfolio author. Existing source headers (including `kccistc` and `rhoblack`) are unchanged; individual function authorship cannot be established solely from the shared source. HAL/CMSIS licensing files are preserved under Drivers. No additional blanket LICENSE is granted. The repository is now public. Permission for team sources, photos, demo video, and any education-derived code must be ensured by the project participants; publication status alone does not establish permission.
