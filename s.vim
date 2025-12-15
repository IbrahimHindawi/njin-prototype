let SessionLoad = 1
let s:so_save = &g:so | let s:siso_save = &g:siso | setg so=0 siso=0 | setl so=-1 siso=-1
let v:this_session=expand("<sfile>:p")
silent only
silent tabonly
cd C:/devel/njin
if expand('%') == '' && !&modified && line('$') <= 1 && getline(1) == ''
  let s:wipebuf = bufnr('%')
endif
let s:shortmess_save = &shortmess
if &shortmess =~ 'A'
  set shortmess=aoOA
else
  set shortmess=aoO
endif
badd +1000 src/njin.c
badd +90 src/shops.c
badd +1 ~/AppData/Local/nvim/init.lua
badd +1 src/njin.h
badd +991 src/win32_njin.c
badd +97 src/string8.c
badd +35 src/string8slice.c
badd +1 src/shops.h
badd +1 resources/light.frag.glsl
badd +1 C:/devel/njin/resources/gamma.glsl
badd +1 resources/unlit.frag.glsl
badd +11 resources/lighting.glsl
badd +52 CMakeLists.txt
badd +1 C:/devel/njin/resources/lighting.types.glsl
badd +1 resources/gui.frag.glsl
badd +1 resources/action.frag.glsl
badd +1 resources/light_mix.frag.glsl
badd +11 scripts/build.bat
badd +19 src/strops.c
badd +185 C:/devel/njin/extern/haikal/src/meta_arena/gen/saha.h
badd +43 C:/Program\ Files/Microsoft\ Visual\ Studio/2022/Community/VC/Tools/MSVC/14.40.33807/include/vcruntime_string.h
badd +678 src/sops.c
badd +1 resources/shaders/light.frag.glsl
badd +1 resources/shaders/lighting.types.glsl
badd +1 resources/shaders/gamma.glsl
badd +2 resources/shaders/mesh.vert.glsl
badd +24 resources/shaders/splat.frag.glsl
badd +1 src/gamestate.h
badd +1 src/gamestate.c
badd +18 src/sops.h
badd +1 resources/shaders/lighting.glsl
badd +1 C:/devel/njin/extern/haikal/src/meta_arena/Map_TYPE.h
badd +28 C:/devel/njin/extern/haikal/src/meta_arena/Map_TYPE.c
badd +40 src/physics.h
badd +325 src/physics.c
badd +1 neo-tree\ filesystem\ [2]
badd +217 src/gops.h
badd +154 src/gops.c
badd +1 src/phops.c
badd +1 src/phops.h
badd +8 C:/devel/njin/extern/haikal/src/meta_arena/gen/Array_Texture.h
badd +1 health://
badd +22 C:/devel/njin/build/compile_commands.json
badd +3 C:/devel/njin/src/BoneInfo.h
badd +8 C:/devel/njin/extern/haikal/src/meta_arena/gen/Array_gops_action_component_payload.h
badd +1 C:/devel/njin/extern/haikal/src/meta_arena/gen/Array.c
argglobal
%argdel
set stal=2
tabnew +setlocal\ bufhidden=wipe
tabnew +setlocal\ bufhidden=wipe
tabnew +setlocal\ bufhidden=wipe
tabnew +setlocal\ bufhidden=wipe
tabnew +setlocal\ bufhidden=wipe
tabnew +setlocal\ bufhidden=wipe
tabrewind
edit CMakeLists.txt
argglobal
balt src/njin.c
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 24,28fold
sil! 29,30fold
sil! 36,41fold
sil! 47,78fold
sil! 82,85fold
sil! 99,102fold
sil! 98,103fold
sil! 110,116fold
sil! 119,122fold
sil! 109,123fold
sil! 133,135fold
sil! 131,137fold
sil! 142,144fold
sil! 140,146fold
sil! 151,153fold
sil! 149,154fold
let &fdl = &fdl
let s:l = 52 - ((0 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 52
normal! 013|
tabnext
edit src/win32_njin.c
argglobal
balt C:/devel/njin/extern/haikal/src/meta_arena/gen/Array.c
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 11,60fold
sil! 64,68fold
sil! 93,94fold
sil! 92,95fold
sil! 104,106fold
sil! 114,116fold
sil! 121,122fold
sil! 127,128fold
sil! 138,139fold
sil! 140,141fold
sil! 136,142fold
sil! 123,144fold
sil! 147,151fold
sil! 155,156fold
sil! 154,157fold
sil! 160,162fold
sil! 175,176fold
sil! 177,180fold
sil! 173,181fold
sil! 170,183fold
sil! 184,185fold
sil! 168,186fold
sil! 187,188fold
sil! 165,190fold
sil! 198,199fold
sil! 196,202fold
sil! 203,204fold
sil! 193,206fold
sil! 209,210fold
sil! 225,227fold
sil! 223,228fold
sil! 231,233fold
sil! 252,254fold
sil! 259,266fold
sil! 257,268fold
sil! 255,270fold
sil! 283,289fold
sil! 293,302fold
sil! 306,310fold
sil! 274,312fold
sil! 337,344fold
sil! 352,353fold
sil! 354,355fold
sil! 372,373fold
sil! 375,376fold
sil! 377,378fold
sil! 374,379fold
sil! 369,380fold
sil! 381,382fold
sil! 387,392fold
sil! 317,395fold
sil! 398,399fold
sil! 400,402fold
sil! 405,408fold
sil! 411,413fold
sil! 416,418fold
sil! 424,426fold
sil! 422,427fold
sil! 433,434fold
sil! 436,437fold
sil! 430,439fold
sil! 451,452fold
sil! 450,456fold
sil! 457,460fold
sil! 442,462fold
sil! 469,470fold
sil! 481,483fold
sil! 486,493fold
sil! 484,493fold
sil! 494,496fold
sil! 497,499fold
sil! 500,502fold
sil! 503,505fold
sil! 506,508fold
sil! 509,511fold
sil! 512,514fold
sil! 515,517fold
sil! 518,520fold
sil! 521,523fold
sil! 524,526fold
sil! 527,529fold
sil! 530,532fold
sil! 535,536fold
sil! 533,538fold
sil! 541,543fold
sil! 545,546fold
sil! 544,547fold
sil! 480,548fold
sil! 476,549fold
sil! 551,553fold
sil! 468,554fold
sil! 467,555fold
sil! 465,556fold
sil! 559,584fold
sil! 587,590fold
sil! 595,597fold
sil! 609,612fold
sil! 615,623fold
sil! 626,627fold
sil! 593,634fold
sil! 586,636fold
sil! 645,647fold
sil! 640,651fold
sil! 698,702fold
sil! 704,705fold
sil! 713,715fold
sil! 736,739fold
sil! 748,750fold
sil! 755,757fold
sil! 770,771fold
sil! 780,781fold
sil! 787,788fold
sil! 805,806fold
sil! 821,824fold
sil! 842,843fold
sil! 813,843fold
sil! 844,846fold
sil! 808,847fold
sil! 854,856fold
sil! 858,859fold
sil! 861,862fold
sil! 864,871fold
sil! 880,882fold
sil! 884,890fold
sil! 891,892fold
sil! 906,907fold
sil! 916,945fold
sil! 947,972fold
sil! 850,973fold
sil! 779,974fold
sil! 778,976fold
sil! 977,979fold
sil! 730,980fold
sil! 981,983fold
sil! 723,984fold
sil! 985,987fold
sil! 663,989fold
let &fdl = &fdl
165
sil! normal! zo
193
sil! normal! zo
let s:l = 991 - ((49 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 991
normal! 011|
tabnext
edit src/njin.h
let s:save_splitbelow = &splitbelow
let s:save_splitright = &splitright
set splitbelow splitright
wincmd _ | wincmd |
vsplit
1wincmd h
wincmd w
let &splitbelow = s:save_splitbelow
let &splitright = s:save_splitright
wincmd t
let s:save_winminheight = &winminheight
let s:save_winminwidth = &winminwidth
set winminheight=0
set winheight=1
set winminwidth=0
set winwidth=1
exe 'vert 1resize ' . ((&columns * 159 + 159) / 318)
exe 'vert 2resize ' . ((&columns * 158 + 159) / 318)
argglobal
balt src/njin.c
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 10,14fold
sil! 18,20fold
sil! 23,25fold
sil! 27,30fold
sil! 33,35fold
sil! 40,42fold
sil! 54,68fold
sil! 52,69fold
sil! 46,70fold
sil! 74,80fold
sil! 84,87fold
sil! 91,96fold
let &fdl = &fdl
let s:l = 6 - ((5 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 6
normal! 010|
wincmd w
argglobal
if bufexists(fnamemodify("src/njin.c", ":p")) | buffer src/njin.c | else | edit src/njin.c | endif
if &buftype ==# 'terminal'
  silent file src/njin.c
endif
balt src/gops.c
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal nofoldenable
silent! normal! zE
sil! 12,28fold
sil! 34,43fold
sil! 48,50fold
sil! 52,71fold
sil! 75,79fold
sil! 83,108fold
sil! 112,114fold
sil! 123,125fold
sil! 133,140fold
sil! 203,205fold
sil! 208,220fold
sil! 224,225fold
sil! 222,226fold
sil! 232,235fold
sil! 230,236fold
sil! 249,250fold
sil! 253,257fold
sil! 259,260fold
sil! 242,264fold
sil! 240,265fold
sil! 278,281fold
sil! 274,282fold
sil! 273,283fold
sil! 268,284fold
sil! 288,289fold
sil! 291,292fold
sil! 287,294fold
sil! 298,300fold
sil! 308,313fold
sil! 314,315fold
sil! 320,321fold
sil! 316,321fold
sil! 307,322fold
sil! 306,323fold
sil! 305,324fold
sil! 303,325fold
sil! 329,334fold
sil! 349,350fold
sil! 348,351fold
sil! 347,352fold
sil! 359,360fold
sil! 358,361fold
sil! 356,362fold
sil! 328,365fold
sil! 374,375fold
sil! 373,376fold
sil! 372,377fold
sil! 384,386fold
sil! 382,387fold
sil! 380,388fold
sil! 368,391fold
sil! 393,394fold
sil! 397,398fold
sil! 400,401fold
sil! 403,404fold
sil! 406,407fold
sil! 396,411fold
sil! 395,412fold
sil! 417,419fold
sil! 415,421fold
sil! 445,446fold
sil! 447,448fold
sil! 449,450fold
sil! 451,452fold
sil! 437,455fold
sil! 424,464fold
sil! 474,475fold
sil! 486,494fold
sil! 495,503fold
sil! 504,519fold
sil! 520,532fold
sil! 533,547fold
sil! 548,549fold
sil! 473,550fold
sil! 467,552fold
sil! 556,563fold
sil! 568,575fold
sil! 610,612fold
sil! 629,633fold
sil! 636,645fold
sil! 555,737fold
sil! 742,776fold
sil! 741,777fold
sil! 807,809fold
sil! 811,812fold
sil! 814,815fold
sil! 817,818fold
sil! 786,819fold
sil! 780,822fold
sil! 831,832fold
sil! 828,833fold
sil! 825,834fold
sil! 853,854fold
sil! 856,857fold
sil! 858,859fold
sil! 846,862fold
sil! 871,873fold
sil! 837,879fold
sil! 894,895fold
sil! 909,910fold
sil! 911,912fold
sil! 907,913fold
sil! 922,923fold
sil! 936,938fold
sil! 941,942fold
sil! 997,998fold
sil! 1020,1021fold
sil! 1023,1024fold
sil! 1026,1027fold
sil! 1029,1030fold
sil! 1043,1051fold
sil! 1053,1056fold
sil! 882,1056fold
sil! 1063,1064fold
sil! 1060,1065fold
sil! 1059,1067fold
sil! 1098,1100fold
sil! 1070,1102fold
sil! 1105,1110fold
sil! 1115,1117fold
sil! 1118,1128fold
sil! 1233,1239fold
sil! 1242,1243fold
sil! 1245,1248fold
sil! 1260,1261fold
sil! 1254,1263fold
sil! 1253,1264fold
sil! 1267,1268fold
sil! 1270,1271fold
sil! 1273,1274fold
sil! 1276,1277fold
sil! 1279,1280fold
sil! 1284,1285fold
sil! 1287,1288fold
sil! 1291,1292fold
sil! 1294,1295fold
sil! 1297,1298fold
sil! 1300,1301fold
sil! 1303,1304fold
sil! 1306,1307fold
sil! 1309,1310fold
sil! 1312,1313fold
sil! 1315,1316fold
sil! 1322,1324fold
sil! 1319,1324fold
sil! 1328,1330fold
sil! 1331,1332fold
sil! 1336,1353fold
sil! 1365,1366fold
sil! 1367,1368fold
sil! 1362,1369fold
sil! 1372,1373fold
sil! 1374,1376fold
sil! 1370,1377fold
sil! 1357,1378fold
sil! 1383,1387fold
sil! 1392,1394fold
sil! 1396,1398fold
sil! 1400,1401fold
sil! 1404,1406fold
sil! 1403,1407fold
sil! 1410,1412fold
sil! 1409,1413fold
sil! 1416,1418fold
sil! 1415,1419fold
sil! 1422,1424fold
sil! 1421,1425fold
sil! 1428,1430fold
sil! 1427,1431fold
sil! 1434,1436fold
sil! 1433,1437fold
sil! 1440,1442fold
sil! 1439,1443fold
sil! 1446,1448fold
sil! 1445,1449fold
sil! 1402,1452fold
sil! 1457,1460fold
sil! 1456,1464fold
sil! 1467,1470fold
sil! 1466,1474fold
sil! 1486,1487fold
sil! 1488,1489fold
sil! 1493,1495fold
sil! 1481,1495fold
sil! 1497,1499fold
sil! 1480,1499fold
sil! 1502,1507fold
sil! 1509,1511fold
sil! 1501,1511fold
sil! 1514,1521fold
sil! 1513,1523fold
sil! 1526,1532fold
sil! 1525,1534fold
sil! 1537,1544fold
sil! 1536,1546fold
sil! 1549,1557fold
sil! 1548,1559fold
sil! 1562,1567fold
sil! 1561,1569fold
sil! 1572,1579fold
sil! 1571,1581fold
sil! 1585,1587fold
sil! 1583,1587fold
sil! 1479,1590fold
sil! 1477,1591fold
sil! 1593,1594fold
sil! 1476,1596fold
sil! 1455,1599fold
sil! 1388,1600fold
sil! 1615,1622fold
sil! 1628,1632fold
sil! 1634,1638fold
sil! 1640,1644fold
sil! 1646,1650fold
sil! 1652,1656fold
sil! 1658,1662fold
sil! 1664,1668fold
sil! 1670,1674fold
sil! 1676,1677fold
sil! 1625,1678fold
sil! 1624,1679fold
sil! 1681,1690fold
sil! 1691,1699fold
sil! 1702,1703fold
sil! 1705,1706fold
sil! 1704,1707fold
sil! 1710,1713fold
sil! 1715,1716fold
sil! 1724,1725fold
sil! 1718,1725fold
sil! 1730,1732fold
sil! 1717,1733fold
sil! 1737,1742fold
sil! 1745,1746fold
sil! 1743,1747fold
sil! 1750,1751fold
sil! 1755,1757fold
sil! 1753,1759fold
sil! 1761,1762fold
sil! 1752,1765fold
sil! 1768,1769fold
sil! 1770,1775fold
sil! 1777,1782fold
sil! 1786,1787fold
sil! 1791,1795fold
sil! 1797,1798fold
sil! 1802,1803fold
sil! 1801,1804fold
sil! 1800,1805fold
sil! 1813,1814fold
sil! 1812,1815fold
sil! 1811,1816fold
sil! 1823,1833fold
sil! 1841,1843fold
sil! 1840,1844fold
sil! 1839,1845fold
sil! 1838,1846fold
sil! 1852,1858fold
sil! 1861,1862fold
sil! 1878,1879fold
sil! 1884,1885fold
sil! 1893,1895fold
sil! 1883,1895fold
sil! 1898,1903fold
sil! 1907,1909fold
sil! 1911,1912fold
sil! 1913,1920fold
sil! 1922,1932fold
sil! 1935,1936fold
sil! 1934,1945fold
sil! 1947,1950fold
sil! 1952,1959fold
sil! 1960,1968fold
sil! 1970,1980fold
sil! 1983,1989fold
sil! 1991,1997fold
sil! 2000,2008fold
sil! 2009,2017fold
sil! 2022,2027fold
sil! 2019,2027fold
sil! 2032,2037fold
sil! 2029,2037fold
sil! 2039,2046fold
sil! 2049,2051fold
sil! 2061,2062fold
sil! 2065,2066fold
sil! 2068,2068fold
sil! 2075,2076fold
sil! 2074,2077fold
sil! 2079,2080fold
sil! 2081,2098fold
sil! 2103,2127fold
sil! 2129,2140fold
sil! 2159,2160fold
sil! 2142,2164fold
sil! 2169,2170fold
sil! 2168,2171fold
sil! 2173,2174fold
sil! 2190,2213fold
sil! 2175,2214fold
sil! 2228,2229fold
sil! 2230,2231fold
sil! 2222,2244fold
sil! 2250,2260fold
sil! 2269,2270fold
sil! 2264,2275fold
sil! 2277,2286fold
sil! 2288,2297fold
sil! 2302,2311fold
sil! 2328,2329fold
sil! 2334,2336fold
sil! 2363,2374fold
sil! 2378,2389fold
sil! 1114,2393fold
let &fdl = &fdl
555
sil! normal! zo
1114
sil! normal! zo
2142
sil! normal! zo
2175
sil! normal! zo
2222
sil! normal! zo
2264
sil! normal! zo
let s:l = 1000 - ((25 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 1000
normal! 09|
wincmd w
exe 'vert 1resize ' . ((&columns * 159 + 159) / 318)
exe 'vert 2resize ' . ((&columns * 158 + 159) / 318)
tabnext
edit src/shops.h
let s:save_splitbelow = &splitbelow
let s:save_splitright = &splitright
set splitbelow splitright
wincmd _ | wincmd |
vsplit
1wincmd h
wincmd w
let &splitbelow = s:save_splitbelow
let &splitright = s:save_splitright
wincmd t
let s:save_winminheight = &winminheight
let s:save_winminwidth = &winminwidth
set winminheight=0
set winheight=1
set winminwidth=0
set winwidth=1
exe 'vert 1resize ' . ((&columns * 159 + 159) / 318)
exe 'vert 2resize ' . ((&columns * 158 + 159) / 318)
argglobal
balt src/sops.h
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 12,16fold
sil! 20,56fold
sil! 61,75fold
sil! 78,81fold
sil! 87,90fold
sil! 97,98fold
let &fdl = &fdl
let s:l = 120 - ((45 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 120
normal! 0
wincmd w
argglobal
if bufexists(fnamemodify("src/shops.c", ":p")) | buffer src/shops.c | else | edit src/shops.c | endif
if &buftype ==# 'terminal'
  silent file src/shops.c
endif
balt src/sops.c
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 10,12fold
sil! 17,20fold
sil! 13,21fold
sil! 28,31fold
sil! 24,33fold
sil! 36,41fold
sil! 44,51fold
sil! 57,58fold
sil! 55,59fold
sil! 63,64fold
sil! 61,65fold
sil! 54,66fold
sil! 69,91fold
sil! 134,136fold
sil! 108,148fold
sil! 102,149fold
sil! 99,154fold
sil! 94,161fold
sil! 167,168fold
sil! 170,172fold
sil! 174,176fold
sil! 181,182fold
sil! 180,183fold
sil! 185,186fold
sil! 195,196fold
sil! 197,198fold
sil! 208,209fold
sil! 164,216fold
sil! 224,225fold
sil! 223,226fold
sil! 228,229fold
sil! 248,249fold
sil! 219,262fold
sil! 270,272fold
sil! 282,286fold
sil! 265,299fold
sil! 307,309fold
sil! 302,331fold
sil! 334,376fold
sil! 382,383fold
sil! 381,386fold
sil! 379,388fold
sil! 399,401fold
sil! 391,404fold
sil! 418,420fold
sil! 423,425fold
sil! 428,430fold
sil! 407,433fold
sil! 439,442fold
sil! 438,443fold
sil! 436,445fold
sil! 448,453fold
let &fdl = &fdl
let s:l = 17 - ((16 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 17
normal! 010|
wincmd w
exe 'vert 1resize ' . ((&columns * 159 + 159) / 318)
exe 'vert 2resize ' . ((&columns * 158 + 159) / 318)
tabnext
edit src/gops.h
let s:save_splitbelow = &splitbelow
let s:save_splitright = &splitright
set splitbelow splitright
wincmd _ | wincmd |
vsplit
1wincmd h
wincmd w
let &splitbelow = s:save_splitbelow
let &splitright = s:save_splitright
wincmd t
let s:save_winminheight = &winminheight
let s:save_winminwidth = &winminwidth
set winminheight=0
set winheight=1
set winminwidth=0
set winwidth=1
exe 'vert 1resize ' . ((&columns * 159 + 159) / 318)
exe 'vert 2resize ' . ((&columns * 158 + 159) / 318)
argglobal
balt C:/devel/njin/extern/haikal/src/meta_arena/gen/Array_gops_action_component_payload.h
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 11,13fold
sil! 15,17fold
sil! 21,23fold
sil! 25,29fold
sil! 34,44fold
sil! 50,63fold
sil! 68,76fold
sil! 81,87fold
sil! 91,94fold
sil! 97,107fold
sil! 111,115fold
sil! 119,124fold
sil! 132,133fold
sil! 128,136fold
sil! 140,141fold
sil! 143,144fold
sil! 148,177fold
sil! 183,188fold
sil! 193,195fold
sil! 200,202fold
sil! 206,208fold
sil! 210,212fold
sil! 217,219fold
sil! 224,226fold
sil! 231,235fold
sil! 240,248fold
sil! 253,255fold
sil! 260,262fold
sil! 268,276fold
sil! 281,290fold
let &fdl = &fdl
let s:l = 217 - ((25 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 217
normal! 05|
wincmd w
argglobal
if bufexists(fnamemodify("src/gops.c", ":p")) | buffer src/gops.c | else | edit src/gops.c | endif
if &buftype ==# 'terminal'
  silent file src/gops.c
endif
balt src/gops.h
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 8,10fold
sil! 13,15fold
sil! 19,20fold
sil! 21,23fold
sil! 16,25fold
sil! 28,30fold
sil! 32,36fold
sil! 31,37fold
sil! 41,50fold
sil! 40,52fold
sil! 56,68fold
sil! 55,70fold
sil! 73,83fold
sil! 87,95fold
sil! 86,97fold
sil! 102,108fold
sil! 101,110fold
sil! 115,121fold
sil! 114,123fold
sil! 128,156fold
sil! 159,160fold
sil! 127,162fold
sil! 165,171fold
sil! 176,181fold
sil! 175,183fold
sil! 187,189fold
sil! 186,191fold
sil! 195,197fold
sil! 194,199fold
sil! 201,203fold
sil! 204,209fold
sil! 212,217fold
sil! 220,225fold
sil! 229,236fold
sil! 240,249fold
sil! 253,258fold
sil! 262,267fold
sil! 270,281fold
sil! 284,296fold
sil! 299,309fold
let &fdl = &fdl
let s:l = 154 - ((32 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 154
normal! 05|
wincmd w
2wincmd w
exe 'vert 1resize ' . ((&columns * 159 + 159) / 318)
exe 'vert 2resize ' . ((&columns * 158 + 159) / 318)
tabnext
edit src/sops.h
let s:save_splitbelow = &splitbelow
let s:save_splitright = &splitright
set splitbelow splitright
wincmd _ | wincmd |
vsplit
1wincmd h
wincmd w
let &splitbelow = s:save_splitbelow
let &splitright = s:save_splitright
wincmd t
let s:save_winminheight = &winminheight
let s:save_winminwidth = &winminwidth
set winminheight=0
set winheight=1
set winminwidth=0
set winwidth=1
exe 'vert 1resize ' . ((&columns * 159 + 159) / 318)
exe 'vert 2resize ' . ((&columns * 158 + 159) / 318)
argglobal
balt C:/devel/njin/src/BoneInfo.h
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 2,3fold
sil! 19,21fold
sil! 24,29fold
sil! 34,35fold
sil! 39,41fold
sil! 43,46fold
sil! 51,53fold
sil! 56,66fold
sil! 68,74fold
sil! 76,78fold
sil! 86,87fold
sil! 82,89fold
sil! 97,105fold
sil! 112,114fold
sil! 119,121fold
sil! 123,125fold
sil! 129,131fold
sil! 135,137fold
sil! 141,150fold
sil! 162,164fold
sil! 166,171fold
sil! 180,184fold
let &fdl = &fdl
let s:l = 18 - ((17 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 18
normal! 0
wincmd w
argglobal
if bufexists(fnamemodify("src/sops.c", ":p")) | buffer src/sops.c | else | edit src/sops.c | endif
if &buftype ==# 'terminal'
  silent file src/sops.c
endif
balt src/sops.h
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 8,10fold
sil! 12,15fold
sil! 11,16fold
sil! 20,24fold
sil! 19,25fold
sil! 29,33fold
sil! 28,34fold
sil! 65,67fold
sil! 37,70fold
sil! 73,95fold
sil! 98,106fold
sil! 111,117fold
sil! 120,122fold
sil! 125,128fold
sil! 134,135fold
sil! 138,139fold
sil! 161,164fold
sil! 165,168fold
sil! 172,175fold
sil! 176,179fold
sil! 153,180fold
sil! 185,189fold
sil! 108,201fold
sil! 204,251fold
sil! 253,278fold
sil! 280,282fold
sil! 284,286fold
sil! 283,287fold
sil! 292,295fold
sil! 291,296fold
sil! 290,297fold
sil! 300,334fold
sil! 339,343fold
sil! 338,346fold
sil! 350,351fold
sil! 348,352fold
sil! 355,356fold
sil! 365,367fold
sil! 360,367fold
sil! 337,369fold
sil! 376,383fold
sil! 384,386fold
sil! 392,397fold
sil! 399,402fold
sil! 373,402fold
sil! 372,404fold
sil! 413,415fold
sil! 407,423fold
sil! 427,432fold
sil! 434,435fold
sil! 426,436fold
sil! 439,441fold
sil! 443,446fold
sil! 453,455fold
sil! 449,457fold
sil! 463,465fold
sil! 460,467fold
sil! 473,475fold
sil! 470,477fold
sil! 442,479fold
sil! 482,490fold
sil! 494,495fold
sil! 498,500fold
sil! 496,501fold
sil! 493,504fold
sil! 509,510fold
sil! 508,511fold
sil! 507,514fold
sil! 519,520fold
sil! 518,521fold
sil! 517,524fold
sil! 527,532fold
sil! 536,537fold
sil! 535,543fold
sil! 547,549fold
sil! 546,556fold
sil! 560,561fold
sil! 559,567fold
sil! 570,572fold
sil! 579,580fold
sil! 584,587fold
sil! 573,592fold
sil! 598,599fold
sil! 596,600fold
sil! 595,602fold
sil! 622,624fold
sil! 618,624fold
sil! 629,631fold
sil! 628,632fold
sil! 614,633fold
sil! 608,636fold
sil! 605,637fold
sil! 646,649fold
sil! 640,650fold
sil! 653,655fold
sil! 657,660fold
sil! 664,665fold
sil! 662,665fold
sil! 656,667fold
sil! 672,673fold
sil! 675,679fold
sil! 681,691fold
sil! 670,691fold
sil! 694,696fold
sil! 704,706fold
sil! 712,717fold
sil! 719,722fold
sil! 724,725fold
sil! 699,726fold
sil! 729,730fold
let &fdl = &fdl
670
sil! normal! zo
let s:l = 679 - ((21 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 679
normal! 079|
wincmd w
exe 'vert 1resize ' . ((&columns * 159 + 159) / 318)
exe 'vert 2resize ' . ((&columns * 158 + 159) / 318)
tabnext
edit src/phops.h
let s:save_splitbelow = &splitbelow
let s:save_splitright = &splitright
set splitbelow splitright
wincmd _ | wincmd |
vsplit
1wincmd h
wincmd w
let &splitbelow = s:save_splitbelow
let &splitright = s:save_splitright
wincmd t
let s:save_winminheight = &winminheight
let s:save_winminwidth = &winminwidth
set winminheight=0
set winheight=1
set winminwidth=0
set winwidth=1
exe 'vert 1resize ' . ((&columns * 159 + 159) / 318)
exe 'vert 2resize ' . ((&columns * 158 + 159) / 318)
argglobal
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 6,9fold
sil! 13,16fold
sil! 20,23fold
let &fdl = &fdl
let s:l = 1 - ((0 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 1
normal! 0
wincmd w
argglobal
if bufexists(fnamemodify("src/phops.c", ":p")) | buffer src/phops.c | else | edit src/phops.c | endif
if &buftype ==# 'terminal'
  silent file src/phops.c
endif
balt src/phops.h
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 16,26fold
sil! 27,29fold
sil! 3,30fold
sil! 51,52fold
sil! 46,59fold
sil! 60,62fold
sil! 33,63fold
sil! 66,67fold
sil! 81,82fold
sil! 83,84fold
sil! 86,87fold
sil! 88,89fold
sil! 104,105fold
sil! 108,109fold
sil! 110,111fold
sil! 112,113fold
sil! 114,115fold
sil! 116,119fold
sil! 123,124fold
sil! 98,126fold
sil! 127,129fold
sil! 71,130fold
sil! 134,135fold
sil! 153,154fold
sil! 156,157fold
sil! 159,160fold
sil! 162,166fold
sil! 149,166fold
sil! 167,169fold
sil! 133,170fold
sil! 182,183fold
sil! 184,185fold
sil! 187,188fold
sil! 189,190fold
sil! 205,207fold
sil! 211,212fold
sil! 215,217fold
sil! 218,220fold
sil! 221,225fold
sil! 227,240fold
sil! 243,244fold
sil! 202,246fold
sil! 247,249fold
sil! 173,250fold
sil! 258,259fold
sil! 256,259fold
sil! 260,261fold
sil! 262,263fold
sil! 253,264fold
sil! 282,283fold
sil! 268,283fold
sil! 293,294fold
sil! 296,297fold
sil! 286,297fold
sil! 301,307fold
sil! 300,308fold
sil! 312,321fold
sil! 311,322fold
sil! 326,338fold
sil! 325,339fold
sil! 354,356fold
sil! 358,360fold
sil! 361,363fold
sil! 343,364fold
let &fdl = &fdl
let s:l = 1 - ((0 * winheight(0) + 25) / 51)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 1
normal! 0
wincmd w
exe 'vert 1resize ' . ((&columns * 159 + 159) / 318)
exe 'vert 2resize ' . ((&columns * 158 + 159) / 318)
tabnext 5
set stal=1
if exists('s:wipebuf') && len(win_findbuf(s:wipebuf)) == 0 && getbufvar(s:wipebuf, '&buftype') isnot# 'terminal'
  silent exe 'bwipe ' . s:wipebuf
endif
unlet! s:wipebuf
set winheight=1 winwidth=20
let &shortmess = s:shortmess_save
let &winminheight = s:save_winminheight
let &winminwidth = s:save_winminwidth
let s:sx = expand("<sfile>:p:r")."x.vim"
if filereadable(s:sx)
  exe "source " . fnameescape(s:sx)
endif
let &g:so = s:so_save | let &g:siso = s:siso_save
set hlsearch
doautoall SessionLoadPost
unlet SessionLoad
" vim: set ft=vim :
