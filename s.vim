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
badd +162 src/njin.c
badd +362 src/shops.c
badd +1 ~/AppData/Local/nvim/init.lua
badd +16 src/njin.h
badd +340 src/win32_njin.c
badd +97 src/string8.c
badd +35 src/string8slice.c
badd +105 src/shops.h
badd +1 resources/light.frag.glsl
badd +1 C:/devel/njin/resources/gamma.glsl
badd +1 resources/unlit.frag.glsl
badd +11 resources/lighting.glsl
badd +92 CMakeLists.txt
badd +1 C:/devel/njin/resources/lighting.types.glsl
badd +1 resources/gui.frag.glsl
badd +1 resources/action.frag.glsl
badd +1 resources/light_mix.frag.glsl
badd +11 scripts/build.bat
badd +19 src/strops.c
badd +185 C:/devel/njin/extern/haikal/src/meta_arena/gen/saha.h
badd +43 C:/Program\ Files/Microsoft\ Visual\ Studio/2022/Community/VC/Tools/MSVC/14.40.33807/include/vcruntime_string.h
badd +113 src/sops.c
badd +31 resources/shaders/light.frag.glsl
badd +1 resources/shaders/lighting.types.glsl
badd +1 resources/shaders/gamma.glsl
badd +2 resources/shaders/mesh.vert.glsl
badd +17 resources/shaders/splat.frag.glsl
badd +65 src/gamestate.h
badd +214 src/gamestate.c
badd +1 src/sops.h
badd +1 resources/shaders/lighting.glsl
badd +1 C:/devel/njin/extern/haikal/src/meta_arena/Map_TYPE.h
badd +28 C:/devel/njin/extern/haikal/src/meta_arena/Map_TYPE.c
badd +0 neo-tree\ filesystem\ [2]
argglobal
%argdel
set stal=2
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
let s:l = 92 - ((15 * winheight(0) + 17) / 35)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 92
normal! 0
tabnext
edit src/njin.c
argglobal
balt src/njin.h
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
let s:l = 162 - ((18 * winheight(0) + 17) / 35)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 162
normal! 05|
tabnext
edit resources/shaders/lighting.glsl
let s:save_splitbelow = &splitbelow
let s:save_splitright = &splitright
set splitbelow splitright
wincmd _ | wincmd |
vsplit
wincmd _ | wincmd |
vsplit
2wincmd h
wincmd w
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
exe 'vert 1resize ' . ((&columns * 76 + 115) / 230)
exe 'vert 2resize ' . ((&columns * 76 + 115) / 230)
exe 'vert 3resize ' . ((&columns * 76 + 115) / 230)
argglobal
balt resources/shaders/lighting.types.glsl
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 1,21fold
sil! 24,47fold
let &fdl = &fdl
let s:l = 1 - ((0 * winheight(0) + 17) / 35)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 1
normal! 0
wincmd w
argglobal
if bufexists(fnamemodify("resources/shaders/splat.frag.glsl", ":p")) | buffer resources/shaders/splat.frag.glsl | else | edit resources/shaders/splat.frag.glsl | endif
if &buftype ==# 'terminal'
  silent file resources/shaders/splat.frag.glsl
endif
balt resources/shaders/gamma.glsl
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 50,51fold
sil! 31,56fold
let &fdl = &fdl
let s:l = 24 - ((15 * winheight(0) + 17) / 35)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 24
normal! 0
wincmd w
argglobal
if bufexists(fnamemodify("resources/shaders/light.frag.glsl", ":p")) | buffer resources/shaders/light.frag.glsl | else | edit resources/shaders/light.frag.glsl | endif
if &buftype ==# 'terminal'
  silent file resources/shaders/light.frag.glsl
endif
balt resources/light_mix.frag.glsl
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 28,29fold
sil! 23,30fold
let &fdl = &fdl
let s:l = 1 - ((0 * winheight(0) + 17) / 35)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 1
normal! 0
wincmd w
exe 'vert 1resize ' . ((&columns * 76 + 115) / 230)
exe 'vert 2resize ' . ((&columns * 76 + 115) / 230)
exe 'vert 3resize ' . ((&columns * 76 + 115) / 230)
tabnext 2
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
