# Credits

Keep these with every copy of Veyra.

| What | Who | Licence | Details |
| --- | --- | --- | --- |
| Soldier, weapons, hand and body movement | DanlyVostok, SpatialNeglect, bobeer, DJMaesen, Ian Mason, CMU Graphics Lab | CC-BY 4.0; CMU: free for any use | [assets/armed/credits.txt](assets/armed/credits.txt) |
| The horde: people | [Microsoft Rocketbox](https://github.com/microsoft/Microsoft-Rocketbox), © 2020 Microsoft | MIT | [assets/horde/ROCKETBOX-LICENSE.txt](assets/horde/ROCKETBOX-LICENSE.txt) |
| Player and infected movement layers | [Ajian Motion contributors](https://github.com/Ajian-Motion/ajian-motion), © 2026 | MIT | [Motion license](assets/horde/AJIAN-LICENSE.txt) |
| The horde: movement, voices | Ian Mason, CMU Graphics Lab, artisticdude | CC-BY 4.0; CMU: free for any use; voices CC0 | [assets/horde/credits.txt](assets/horde/credits.txt) |
| The helicopter | [Hind Attack Helicopter](https://sketchfab.com/3d-models/hind-attack-helicopter-bb65bdfde2c54007a52dfbe1d91d930d) by [Ashley Aslett](https://sketchfab.com/AshleyAslett) | [CC-BY 4.0](https://creativecommons.org/licenses/by/4.0/) | [assets/horde/credits.txt](assets/horde/credits.txt). Changed: parts joined into three, blades replaced by a blur, colours dulled, pictures made smaller and repacked |
| Gunshots | The Free Firearm Sound Library | CC0 | [assets/armed/credits.txt](assets/armed/credits.txt) |
| Sea, lake, wind and rain recordings | Luftrum, Dsw4 and others | CC-BY 3.0, public domain, CC0 | [assets/field/credits.txt](assets/field/credits.txt) |
| Footstep recordings | see the file | CC0 | [assets/field/boots-credits.txt](assets/field/boots-credits.txt) |
| Ground materials | Poly Haven | CC0 | [assets/Surfaces.txt](assets/Surfaces.txt) |
| Lettering | Liberation Sans, Noto Serif | SIL Open Font License | drawn into `assets/text.bin` by `fonts.mm` |
| Network encryption | libsodium | ISC | libsodium-LICENSE.txt in the app resources |
| Voice codec | Opus | BSD 3-Clause | opus-LICENSE.txt in the app resources |
| Field card paper and ink | Cut from an image made with ChatGPT image generation, as its embedded record states | [OpenAI Terms of Use](https://openai.com/policies/terms-of-use/) | `assets/source/field-cards.png`, `assets/armed/field-paper.png`, `assets/armed/field-ink.png` |
| Lettering in the visions | UnifrakturCook, j. 'mach' wust and Peter Wiegel | SIL Open Font License 1.1 | [assets/source/fonts/unifrakturcook-OFL.txt](assets/source/fonts/unifrakturcook-OFL.txt) |
| Engine | RAKT | MIT | [rakt/kit/LICENSE](rakt/kit/LICENSE) |

## The Pale Shore · 0.43.0

The source, mission writing, procedural score, radio processing, procedural props, shaders and tests are part of [Veyra by notakshayp](https://github.com/notakshayp/Veyra) under the [MIT licence](LICENSE). The earlier recordings and all model and animation attributions remain in the files above. There are no new third-party models or motion clips in this pass.

The procedural score is available in the listening archive only. The mission and the walk use environmental sound without a backing track. The receiver engravings, field card rules and marks, crystal fissures, combat camera, the simulated fire and smoke flipbooks (`assets/armed/gas-*.png`) and the synthesised fire, ice, current and impact sounds are original work for Veyra.

Two outdoor gunshot attacks generated with [OpenAI Sound](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex) are packed in [report.bin](assets/armed/report.bin). The loader blends these into the CC0 firearm recordings for all five weapons. [OpenAI Terms of Use](https://openai.com/policies/terms-of-use/) apply to the generated effects.

The WAV files in the list below are AI-generated game audio made with [OpenAI Sound](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex) for Veyra. Their source terms are the [OpenAI Terms of Use](https://openai.com/policies/terms-of-use/). These files are separate from the CC0 libraries. The performances use fictional voices. The Stone shares the original Dispatch voice with layered, pitch-shifted reflections. Earlier timing and edits are documented in [takes.json](tools/takes.json) and [split_takes.py](tools/split_takes.py).

| Asset group | Source and terms | Files |
| --- | --- | --- |
| Dispatch · 11 | [OpenAI Sound](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex) · [terms](https://openai.com/policies/terms-of-use/) | `assets/horde/radio/` blind.wav, blood1.wav, caller1.wav, crawl1.wav, go1.wav, go2.wav, hurt1.wav, nogun.wav, seen.wav, shot1.wav, tall.wav |
| Four, Rao, Finch and Dispatch · 37 new lines in 0.48 | [OpenAI Sound](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex) · [terms](https://openai.com/policies/terms-of-use/) | `assets/horde/radio/` ans1.wav, ans3.wav, ans6.wav, ans6b.wav, ans7.wav, ans7b.wav, ans8.wav, ask1.wav, ask2.wav, ask3.wav, ask3b.wav, ask4.wav, ask5.wav, ask6.wav, ask6b.wav, ask7.wav, ask7b.wav, ask8.wav, dead1.wav, hold1.wav, hold2.wav, hold3.wav, hold4.wav, hold5.wav, hold6.wav, lab1.wav, lab2.wav, lab3.wav, lab4.wav, lab5.wav, lab6.wav, lab7.wav, out1.wav, out2.wav, out3.wav, out4.wav, way1.wav |
| Finch · 27 | [OpenAI Sound](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex) · [terms](https://openai.com/policies/terms-of-use/) | `assets/horde/radio/` ak.wav, alarmb.wav, campoutb.wav, clear.wav, clearc.wav, dark.wav, end.wav, fineb.wav, hull.wav, hullc.wav, low.wav, m4b.wav, pistol.wav, pumpb.wav, rain.wav, rainc.wav, ridgeb.wav, ringb.wav, smgb.wav, still.wav, stillc.wav, surf.wav, surfc.wav, waitb.wav, wood.wav, woodc.wav |
| Stone · 6 | [OpenAI Sound](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex) · [terms](https://openai.com/policies/terms-of-use/) | `assets/horde/radio/` deep.wav, deepb.wav, deepc.wav, hold.wav, holdb.wav, holdc.wav,  |
| Creature sounds · 72 | [OpenAI Sound](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex) · [terms](https://openai.com/policies/terms-of-use/) | `assets/horde/foley/` attack1.wav, attack2.wav, attack3.wav, attack4.wav, attack5.wav, attack6.wav, attack7.wav, attack8.wav, pursuit1.wav, pursuit2.wav, pursuit3.wav, pursuit4.wav, pursuit5.wav, pursuit6.wav, pursuit7.wav, pursuit8.wav, call1.wav, call2.wav, call3.wav, call4.wav, call5.wav, call6.wav, call7.wav, call8.wav, choke1.wav, choke2.wav, choke3.wav, choke4.wav, choke5.wav, choke6.wav, choke7.wav, choke8.wav, die1.wav, die2.wav, die3.wav, die4.wav, die5.wav, die6.wav, die7.wav, die8.wav, hear1.wav, hear2.wav, hear3.wav, hear4.wav, hear5.wav, hear6.wav, hear7.wav, hear8.wav, hunt1.wav, hunt2.wav, hunt3.wav, hunt4.wav, hunt5.wav, hunt6.wav, hunt7.wav, hunt8.wav, hurt1.wav, hurt2.wav, hurt3.wav, hurt4.wav, hurt5.wav, hurt6.wav, hurt7.wav, hurt8.wav, idle1.wav, idle2.wav, idle3.wav, idle4.wav, idle5.wav, idle6.wav, idle7.wav, idle8.wav |
| Unknown transmissions · 12 | [OpenAI Sound](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex) · [terms](https://openai.com/policies/terms-of-use/) | `assets/horde/radio/` lost01.wav through lost12.wav |
| Additional creature sounds · 11 | [OpenAI Sound](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex) · [terms](https://openai.com/policies/terms-of-use/) | `assets/horde/foley/` idle9.wav, idle10.wav, hear9.wav, hunt9.wav, hunt10.wav, attack9.wav, hurt9.wav, die9.wav, choke9.wav, call9.wav, call10.wav |
| Field and mechanical effects · 39 | [OpenAI Sound](https://help.openai.com/en/articles/20001764-generating-sound-in-chatgpt-and-codex) · [terms](https://openai.com/policies/terms-of-use/) | `assets/horde/foley/` ache.wav, afraid.wav, air.wav, baregrass.wav, barerock.wav, baresand.wav, bolt.wav, bone.wav, boom.wav, bootgrass.wav, bootrock.wav, bootsand.wav, bootwater.wav, brass.wav, calm.wav, cloth.wav, distant.wav, effort.wav, exhausted.wav, flesh.wav, flyR.wav, groan.wav, in.wav, key.wav, out.wav, pain.wav, pump.wav, recover.wav, release.wav, rip.wav, rush.wav, sand.wav, seam.wav, shell.wav, stone.wav, thump.wav, water.wav, winded.wav, wood.wav |

The two new groups for 0.46 were split from separate masters, mixed to mono, levelled and faded at their boundaries. They use 48 kHz, 16-bit PCM. Dialogue receives its radio treatment in the game.
