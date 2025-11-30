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
badd +631 src/njin.c
badd +148 src/shops.c
badd +1 ~/AppData/Local/nvim/init.lua
badd +4 src/njin.h
badd +135 src/win32_njin.c
badd +95 src/string8.c
badd +35 src/string8slice.c
badd +83 src/shops.h
badd +31 resources/light.frag.glsl
badd +1 C:/devel/njin/resources/gamma.glsl
badd +1 resources/unlit.frag.glsl
badd +11 resources/lighting.glsl
badd +39 CMakeLists.txt
badd +0 C:/devel/njin/resources/lighting.types.glsl
badd +2 resources/gui.frag.glsl
badd +33 resources/action.frag.glsl
badd +202 resources/light_mix.frag.glsl
badd +11 scripts/build.bat
badd +19 src/strops.c
badd +118 C:/devel/njin/extern/haikal/src/meta_arena/gen/saha.h
badd +43 C:/Program\ Files/Microsoft\ Visual\ Studio/2022/Community/VC/Tools/MSVC/14.40.33807/include/vcruntime_string.h
badd +5 src/sops.c
argglobal
%argdel
set stal=2
tabnew +setlocal\ bufhidden=wipe
tabnew +setlocal\ bufhidden=wipe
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
sil! 93,96fold
sil! 92,97fold
sil! 104,110fold
sil! 113,116fold
sil! 103,117fold
sil! 127,129fold
sil! 125,131fold
sil! 136,138fold
sil! 134,140fold
sil! 145,147fold
sil! 143,148fold
let &fdl = &fdl
let s:l = 39 - ((0 * winheight(0) + 22) / 45)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 39
normal! 0
tabnext
edit src/njin.h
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
sil! 13,17fold
sil! 21,23fold
sil! 26,28fold
sil! 30,33fold
sil! 36,38fold
sil! 43,45fold
sil! 57,71fold
sil! 55,72fold
sil! 49,73fold
sil! 77,83fold
sil! 87,90fold
sil! 94,99fold
let &fdl = &fdl
let s:l = 4 - ((3 * winheight(0) + 22) / 45)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 4
normal! 03|
tabnext
edit src/njin.c
wincmd t
let s:save_winminheight = &winminheight
let s:save_winminwidth = &winminwidth
set winminheight=0
set winheight=1
set winminwidth=0
set winwidth=1
argglobal
balt C:/Program\ Files/Microsoft\ Visual\ Studio/2022/Community/VC/Tools/MSVC/14.40.33807/include/vcruntime_string.h
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 12,15fold
sil! 33,42fold
sil! 47,49fold
sil! 51,69fold
sil! 73,77fold
sil! 81,106fold
sil! 110,112fold
sil! 121,123fold
sil! 131,138fold
sil! 193,195fold
sil! 198,210fold
sil! 214,215fold
sil! 212,216fold
sil! 222,225fold
sil! 220,226fold
sil! 239,240fold
sil! 243,247fold
sil! 249,250fold
sil! 232,254fold
sil! 230,255fold
sil! 268,271fold
sil! 264,272fold
sil! 263,273fold
sil! 258,274fold
sil! 278,279fold
sil! 281,282fold
sil! 277,284fold
sil! 288,290fold
sil! 298,303fold
sil! 304,305fold
sil! 310,311fold
sil! 306,311fold
sil! 297,312fold
sil! 296,313fold
sil! 295,314fold
sil! 293,315fold
sil! 319,324fold
sil! 339,340fold
sil! 338,341fold
sil! 337,342fold
sil! 349,350fold
sil! 348,351fold
sil! 346,352fold
sil! 318,355fold
sil! 364,365fold
sil! 363,366fold
sil! 362,367fold
sil! 374,376fold
sil! 372,377fold
sil! 370,378fold
sil! 358,381fold
sil! 383,384fold
sil! 387,388fold
sil! 390,391fold
sil! 393,394fold
sil! 396,397fold
sil! 386,401fold
sil! 385,402fold
sil! 407,409fold
sil! 405,411fold
sil! 434,435fold
sil! 437,438fold
sil! 439,440fold
sil! 426,443fold
sil! 414,451fold
sil! 461,462fold
sil! 470,478fold
sil! 479,493fold
sil! 494,508fold
sil! 509,510fold
sil! 460,511fold
sil! 454,513fold
sil! 517,524fold
sil! 529,536fold
sil! 571,574fold
sil! 589,593fold
sil! 596,605fold
sil! 635,636fold
sil! 664,666fold
sil! 516,688fold
sil! 692,726fold
sil! 691,727fold
sil! 757,759fold
sil! 761,762fold
sil! 764,765fold
sil! 767,768fold
sil! 736,769fold
sil! 730,772fold
sil! 781,782fold
sil! 778,783fold
sil! 775,784fold
sil! 803,804fold
sil! 806,807fold
sil! 808,809fold
sil! 796,812fold
sil! 821,823fold
sil! 787,829fold
sil! 844,845fold
sil! 859,860fold
sil! 861,862fold
sil! 857,863fold
sil! 872,873fold
sil! 886,888fold
sil! 891,892fold
sil! 947,948fold
sil! 970,971fold
sil! 973,974fold
sil! 976,977fold
sil! 979,980fold
sil! 993,1001fold
sil! 1003,1006fold
sil! 832,1006fold
sil! 1013,1014fold
sil! 1010,1015fold
sil! 1009,1017fold
sil! 1048,1050fold
sil! 1020,1052fold
sil! 1055,1060fold
sil! 1065,1067fold
sil! 1068,1078fold
sil! 1080,1086fold
sil! 1089,1090fold
sil! 1092,1095fold
sil! 1107,1108fold
sil! 1101,1110fold
sil! 1100,1111fold
sil! 1114,1115fold
sil! 1117,1118fold
sil! 1120,1121fold
sil! 1123,1124fold
sil! 1126,1127fold
sil! 1131,1132fold
sil! 1134,1135fold
sil! 1138,1139fold
sil! 1141,1142fold
sil! 1144,1145fold
sil! 1147,1148fold
sil! 1150,1151fold
sil! 1153,1154fold
sil! 1156,1157fold
sil! 1159,1160fold
sil! 1162,1163fold
sil! 1169,1171fold
sil! 1166,1171fold
sil! 1175,1177fold
sil! 1178,1179fold
sil! 1183,1200fold
sil! 1212,1213fold
sil! 1214,1215fold
sil! 1209,1216fold
sil! 1219,1220fold
sil! 1221,1223fold
sil! 1217,1224fold
sil! 1204,1225fold
sil! 1230,1234fold
sil! 1239,1241fold
sil! 1243,1245fold
sil! 1247,1248fold
sil! 1251,1253fold
sil! 1250,1254fold
sil! 1257,1259fold
sil! 1256,1260fold
sil! 1263,1265fold
sil! 1262,1266fold
sil! 1269,1271fold
sil! 1268,1272fold
sil! 1275,1277fold
sil! 1274,1278fold
sil! 1281,1283fold
sil! 1280,1284fold
sil! 1287,1289fold
sil! 1286,1290fold
sil! 1293,1295fold
sil! 1292,1296fold
sil! 1249,1299fold
sil! 1304,1307fold
sil! 1303,1311fold
sil! 1314,1317fold
sil! 1313,1321fold
sil! 1333,1334fold
sil! 1335,1336fold
sil! 1340,1342fold
sil! 1328,1342fold
sil! 1344,1346fold
sil! 1327,1346fold
sil! 1349,1354fold
sil! 1356,1358fold
sil! 1348,1358fold
sil! 1361,1368fold
sil! 1360,1370fold
sil! 1373,1379fold
sil! 1372,1381fold
sil! 1384,1391fold
sil! 1383,1393fold
sil! 1396,1404fold
sil! 1395,1406fold
sil! 1409,1414fold
sil! 1408,1416fold
sil! 1419,1426fold
sil! 1418,1428fold
sil! 1432,1434fold
sil! 1430,1434fold
sil! 1326,1437fold
sil! 1324,1438fold
sil! 1440,1441fold
sil! 1323,1443fold
sil! 1302,1446fold
sil! 1235,1447fold
sil! 1462,1469fold
sil! 1475,1479fold
sil! 1481,1485fold
sil! 1487,1491fold
sil! 1493,1497fold
sil! 1499,1503fold
sil! 1505,1509fold
sil! 1511,1515fold
sil! 1517,1521fold
sil! 1523,1524fold
sil! 1472,1525fold
sil! 1471,1526fold
sil! 1528,1537fold
sil! 1538,1546fold
sil! 1549,1550fold
sil! 1552,1553fold
sil! 1551,1554fold
sil! 1557,1560fold
sil! 1562,1563fold
sil! 1571,1572fold
sil! 1565,1572fold
sil! 1577,1579fold
sil! 1564,1580fold
sil! 1584,1589fold
sil! 1592,1593fold
sil! 1590,1594fold
sil! 1597,1598fold
sil! 1602,1604fold
sil! 1600,1606fold
sil! 1608,1609fold
sil! 1599,1612fold
sil! 1615,1616fold
sil! 1617,1622fold
sil! 1624,1629fold
sil! 1633,1634fold
sil! 1638,1642fold
sil! 1644,1645fold
sil! 1649,1650fold
sil! 1648,1651fold
sil! 1647,1652fold
sil! 1660,1661fold
sil! 1659,1662fold
sil! 1658,1663fold
sil! 1670,1680fold
sil! 1688,1690fold
sil! 1687,1691fold
sil! 1686,1692fold
sil! 1685,1693fold
sil! 1699,1705fold
sil! 1708,1709fold
sil! 1725,1726fold
sil! 1731,1732fold
sil! 1740,1742fold
sil! 1730,1742fold
sil! 1745,1750fold
sil! 1754,1756fold
sil! 1758,1759fold
sil! 1760,1767fold
sil! 1769,1779fold
sil! 1782,1783fold
sil! 1781,1792fold
sil! 1794,1797fold
sil! 1799,1806fold
sil! 1807,1815fold
sil! 1817,1827fold
sil! 1830,1836fold
sil! 1838,1844fold
sil! 1847,1855fold
sil! 1859,1861fold
sil! 1856,1864fold
sil! 1869,1874fold
sil! 1866,1874fold
sil! 1876,1883fold
sil! 1886,1888fold
sil! 1902,1903fold
sil! 1905,1906fold
sil! 1981,1982fold
sil! 1980,1983fold
sil! 1985,1986fold
sil! 1987,2003fold
sil! 2008,2013fold
sil! 2015,2020fold
sil! 2022,2026fold
sil! 2030,2063fold
sil! 2080,2081fold
sil! 2028,2085fold
sil! 2090,2091fold
sil! 2089,2092fold
sil! 2094,2095fold
sil! 2099,2107fold
sil! 2109,2117fold
sil! 2119,2123fold
sil! 2096,2138fold
sil! 2153,2154fold
sil! 2155,2156fold
sil! 2146,2171fold
sil! 2176,2186fold
sil! 2195,2196fold
sil! 2190,2201fold
sil! 2203,2212fold
sil! 2214,2223fold
sil! 2228,2237fold
sil! 2254,2255fold
sil! 2260,2262fold
sil! 2289,2302fold
sil! 2305,2318fold
sil! 1064,2322fold
let &fdl = &fdl
let s:l = 631 - ((16 * winheight(0) + 22) / 45)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 631
normal! 021|
tabnext
edit src/strops.c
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
sil! 9,11fold
sil! 15,17fold
sil! 21,22fold
sil! 27,28fold
sil! 3,32fold
let &fdl = &fdl
let s:l = 19 - ((18 * winheight(0) + 22) / 45)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 19
normal! 0
tabnext
edit src/shops.c
argglobal
balt ~/AppData/Local/nvim/init.lua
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
sil! 44,50fold
sil! 54,75fold
sil! 118,120fold
sil! 92,132fold
sil! 86,133fold
sil! 83,138fold
sil! 78,145fold
sil! 151,152fold
sil! 154,156fold
sil! 161,162fold
sil! 160,163fold
sil! 165,166fold
sil! 175,176fold
sil! 177,178fold
sil! 188,189fold
sil! 148,196fold
sil! 204,205fold
sil! 203,206fold
sil! 208,209fold
sil! 228,229fold
sil! 199,240fold
sil! 248,249fold
sil! 247,250fold
sil! 252,253fold
sil! 272,273fold
sil! 243,284fold
sil! 289,292fold
sil! 287,294fold
sil! 305,307fold
sil! 297,310fold
let &fdl = &fdl
148
sil! normal! zo
199
sil! normal! zo
243
sil! normal! zo
let s:l = 148 - ((22 * winheight(0) + 22) / 45)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 148
normal! 06|
tabnext
edit src/string8.c
argglobal
balt src/string8slice.c
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 5,6fold
sil! 9,15fold
sil! 18,23fold
sil! 26,31fold
sil! 34,38fold
sil! 47,48fold
sil! 41,52fold
sil! 55,61fold
sil! 64,70fold
sil! 73,74fold
sil! 77,79fold
sil! 90,92fold
sil! 82,105fold
sil! 108,110fold
sil! 113,116fold
sil! 119,120fold
let &fdl = &fdl
let s:l = 95 - ((22 * winheight(0) + 22) / 45)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 95
normal! 016|
tabnext
edit resources/light.frag.glsl
let s:save_splitbelow = &splitbelow
let s:save_splitright = &splitright
set splitbelow splitright
wincmd _ | wincmd |
vsplit
wincmd _ | wincmd |
vsplit
2wincmd h
wincmd w
wincmd _ | wincmd |
split
1wincmd k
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
wincmd =
argglobal
balt C:/devel/njin/resources/gamma.glsl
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
let s:l = 27 - ((26 * winheight(0) + 22) / 45)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 27
normal! 0
wincmd w
argglobal
if bufexists(fnamemodify("resources/action.frag.glsl", ":p")) | buffer resources/action.frag.glsl | else | edit resources/action.frag.glsl | endif
if &buftype ==# 'terminal'
  silent file resources/action.frag.glsl
endif
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 12,32fold
let &fdl = &fdl
let s:l = 33 - ((21 * winheight(0) + 11) / 22)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 33
normal! 0
wincmd w
argglobal
if bufexists(fnamemodify("resources/gui.frag.glsl", ":p")) | buffer resources/gui.frag.glsl | else | edit resources/gui.frag.glsl | endif
if &buftype ==# 'terminal'
  silent file resources/gui.frag.glsl
endif
balt resources/light.frag.glsl
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 12,30fold
let &fdl = &fdl
let s:l = 1 - ((0 * winheight(0) + 11) / 22)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 1
normal! 0
wincmd w
argglobal
if bufexists(fnamemodify("resources/light_mix.frag.glsl", ":p")) | buffer resources/light_mix.frag.glsl | else | edit resources/light_mix.frag.glsl | endif
if &buftype ==# 'terminal'
  silent file resources/light_mix.frag.glsl
endif
balt resources/light.frag.glsl
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 41,43fold
sil! 46,49fold
sil! 52,64fold
sil! 74,84fold
sil! 73,85fold
sil! 67,87fold
sil! 94,97fold
sil! 90,99fold
sil! 105,118fold
sil! 121,137fold
sil! 146,150fold
sil! 163,166fold
sil! 162,167fold
sil! 153,169fold
sil! 196,197fold
sil! 175,207fold
let &fdl = &fdl
let s:l = 202 - ((22 * winheight(0) + 22) / 45)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 202
normal! 05|
wincmd w
wincmd =
tabnext
edit scripts/build.bat
argglobal
balt resources/action.frag.glsl
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
let &fdl = &fdl
let s:l = 11 - ((10 * winheight(0) + 22) / 45)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 11
normal! 020|
tabnext
edit C:/devel/njin/extern/haikal/src/meta_arena/gen/saha.h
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
sil! 13,19fold
sil! 46,47fold
sil! 63,64fold
sil! 62,65fold
sil! 50,67fold
sil! 73,74fold
sil! 70,81fold
sil! 85,87fold
sil! 97,99fold
sil! 105,108fold
sil! 111,115fold
sil! 118,120fold
sil! 100,123fold
sil! 126,128fold
sil! 129,131fold
sil! 134,136fold
sil! 84,146fold
sil! 149,152fold
sil! 155,159fold
sil! 163,168fold
sil! 162,171fold
sil! 174,175fold
sil! 178,180fold
sil! 183,187fold
sil! 196,198fold
sil! 195,200fold
sil! 192,202fold
sil! 209,212fold
sil! 205,213fold
sil! 216,218fold
let &fdl = &fdl
84
sil! normal! zo
100
sil! normal! zo
let s:l = 118 - ((24 * winheight(0) + 22) / 45)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 118
normal! 08|
tabnext 3
set stal=1
if exists('s:wipebuf') && len(win_findbuf(s:wipebuf)) == 0 && getbufvar(s:wipebuf, '&buftype') isnot# 'terminal'
  silent exe 'bwipe ' . s:wipebuf
endif
unlet! s:wipebuf
set winheight=1 winwidth=20
let &shortmess = s:shortmess_save
let s:sx = expand("<sfile>:p:r")."x.vim"
if filereadable(s:sx)
  exe "source " . fnameescape(s:sx)
endif
let &g:so = s:so_save | let &g:siso = s:siso_save
set hlsearch
doautoall SessionLoadPost
unlet SessionLoad
" vim: set ft=vim :
