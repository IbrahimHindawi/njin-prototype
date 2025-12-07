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
badd +1081 src/njin.c
badd +319 src/shops.c
badd +1 ~/AppData/Local/nvim/init.lua
badd +4 src/njin.h
badd +897 src/win32_njin.c
badd +95 src/string8.c
badd +35 src/string8slice.c
badd +83 src/shops.h
badd +1 resources/light.frag.glsl
badd +1 C:/devel/njin/resources/gamma.glsl
badd +1 resources/unlit.frag.glsl
badd +11 resources/lighting.glsl
badd +39 CMakeLists.txt
badd +1 C:/devel/njin/resources/lighting.types.glsl
badd +1 resources/gui.frag.glsl
badd +1 resources/action.frag.glsl
badd +1 resources/light_mix.frag.glsl
badd +11 scripts/build.bat
badd +19 src/strops.c
badd +118 C:/devel/njin/extern/haikal/src/meta_arena/gen/saha.h
badd +43 C:/Program\ Files/Microsoft\ Visual\ Studio/2022/Community/VC/Tools/MSVC/14.40.33807/include/vcruntime_string.h
badd +659 src/sops.c
badd +1 resources/shaders/light.frag.glsl
badd +32 resources/shaders/lighting.types.glsl
badd +15 resources/shaders/gamma.glsl
badd +2 resources/shaders/mesh.vert.glsl
badd +1 resources/shaders/splat.frag.glsl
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
sil! 98,101fold
sil! 97,102fold
sil! 109,115fold
sil! 118,121fold
sil! 108,122fold
sil! 132,134fold
sil! 130,136fold
sil! 141,143fold
sil! 139,145fold
sil! 150,152fold
sil! 148,153fold
let &fdl = &fdl
let s:l = 39 - ((0 * winheight(0) + 19) / 38)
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
let s:l = 4 - ((2 * winheight(0) + 19) / 38)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 4
normal! 03|
tabnext
edit src/njin.c
argglobal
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
sil! 12,28fold
sil! 34,43fold
sil! 48,50fold
sil! 52,70fold
sil! 74,78fold
sil! 82,107fold
sil! 111,113fold
sil! 122,124fold
sil! 132,139fold
sil! 194,196fold
sil! 199,211fold
sil! 215,216fold
sil! 213,217fold
sil! 223,226fold
sil! 221,227fold
sil! 240,241fold
sil! 244,248fold
sil! 250,251fold
sil! 233,255fold
sil! 231,256fold
sil! 269,272fold
sil! 265,273fold
sil! 264,274fold
sil! 259,275fold
sil! 279,280fold
sil! 282,283fold
sil! 278,285fold
sil! 289,291fold
sil! 299,304fold
sil! 305,306fold
sil! 311,312fold
sil! 307,312fold
sil! 298,313fold
sil! 297,314fold
sil! 296,315fold
sil! 294,316fold
sil! 320,325fold
sil! 340,341fold
sil! 339,342fold
sil! 338,343fold
sil! 350,351fold
sil! 349,352fold
sil! 347,353fold
sil! 319,356fold
sil! 365,366fold
sil! 364,367fold
sil! 363,368fold
sil! 375,377fold
sil! 373,378fold
sil! 371,379fold
sil! 359,382fold
sil! 384,385fold
sil! 388,389fold
sil! 391,392fold
sil! 394,395fold
sil! 397,398fold
sil! 387,402fold
sil! 386,403fold
sil! 408,410fold
sil! 406,412fold
sil! 435,436fold
sil! 437,438fold
sil! 439,440fold
sil! 427,443fold
sil! 415,451fold
sil! 461,462fold
sil! 473,481fold
sil! 482,490fold
sil! 491,506fold
sil! 507,521fold
sil! 522,523fold
sil! 460,524fold
sil! 454,526fold
sil! 530,537fold
sil! 542,549fold
sil! 584,586fold
sil! 602,606fold
sil! 609,618fold
sil! 529,699fold
sil! 703,737fold
sil! 702,738fold
sil! 768,770fold
sil! 772,773fold
sil! 775,776fold
sil! 778,779fold
sil! 747,780fold
sil! 741,783fold
sil! 792,793fold
sil! 789,794fold
sil! 786,795fold
sil! 814,815fold
sil! 817,818fold
sil! 819,820fold
sil! 807,823fold
sil! 832,834fold
sil! 798,840fold
sil! 855,856fold
sil! 870,871fold
sil! 872,873fold
sil! 868,874fold
sil! 883,884fold
sil! 897,899fold
sil! 902,903fold
sil! 958,959fold
sil! 980,981fold
sil! 983,984fold
sil! 986,987fold
sil! 989,990fold
sil! 1003,1011fold
sil! 1013,1016fold
sil! 843,1016fold
sil! 1023,1024fold
sil! 1020,1025fold
sil! 1019,1027fold
sil! 1058,1060fold
sil! 1030,1062fold
sil! 1065,1070fold
sil! 1075,1077fold
sil! 1078,1088fold
sil! 1090,1096fold
sil! 1099,1100fold
sil! 1102,1105fold
sil! 1117,1118fold
sil! 1111,1120fold
sil! 1110,1121fold
sil! 1124,1125fold
sil! 1127,1128fold
sil! 1130,1131fold
sil! 1133,1134fold
sil! 1136,1137fold
sil! 1141,1142fold
sil! 1144,1145fold
sil! 1148,1149fold
sil! 1151,1152fold
sil! 1154,1155fold
sil! 1157,1158fold
sil! 1160,1161fold
sil! 1163,1164fold
sil! 1166,1167fold
sil! 1169,1170fold
sil! 1172,1173fold
sil! 1179,1181fold
sil! 1176,1181fold
sil! 1185,1187fold
sil! 1188,1189fold
sil! 1193,1210fold
sil! 1222,1223fold
sil! 1224,1225fold
sil! 1219,1226fold
sil! 1229,1230fold
sil! 1231,1233fold
sil! 1227,1234fold
sil! 1214,1235fold
sil! 1240,1244fold
sil! 1249,1251fold
sil! 1253,1255fold
sil! 1257,1258fold
sil! 1261,1263fold
sil! 1260,1264fold
sil! 1267,1269fold
sil! 1266,1270fold
sil! 1273,1275fold
sil! 1272,1276fold
sil! 1279,1281fold
sil! 1278,1282fold
sil! 1285,1287fold
sil! 1284,1288fold
sil! 1291,1293fold
sil! 1290,1294fold
sil! 1297,1299fold
sil! 1296,1300fold
sil! 1303,1305fold
sil! 1302,1306fold
sil! 1259,1309fold
sil! 1314,1317fold
sil! 1313,1321fold
sil! 1324,1327fold
sil! 1323,1331fold
sil! 1343,1344fold
sil! 1345,1346fold
sil! 1350,1352fold
sil! 1338,1352fold
sil! 1354,1356fold
sil! 1337,1356fold
sil! 1359,1364fold
sil! 1366,1368fold
sil! 1358,1368fold
sil! 1371,1378fold
sil! 1370,1380fold
sil! 1383,1389fold
sil! 1382,1391fold
sil! 1394,1401fold
sil! 1393,1403fold
sil! 1406,1414fold
sil! 1405,1416fold
sil! 1419,1424fold
sil! 1418,1426fold
sil! 1429,1436fold
sil! 1428,1438fold
sil! 1442,1444fold
sil! 1440,1444fold
sil! 1336,1447fold
sil! 1334,1448fold
sil! 1450,1451fold
sil! 1333,1453fold
sil! 1312,1456fold
sil! 1245,1457fold
sil! 1472,1479fold
sil! 1485,1489fold
sil! 1491,1495fold
sil! 1497,1501fold
sil! 1503,1507fold
sil! 1509,1513fold
sil! 1515,1519fold
sil! 1521,1525fold
sil! 1527,1531fold
sil! 1533,1534fold
sil! 1482,1535fold
sil! 1481,1536fold
sil! 1538,1547fold
sil! 1548,1556fold
sil! 1559,1560fold
sil! 1562,1563fold
sil! 1561,1564fold
sil! 1567,1570fold
sil! 1572,1573fold
sil! 1581,1582fold
sil! 1575,1582fold
sil! 1587,1589fold
sil! 1574,1590fold
sil! 1594,1599fold
sil! 1602,1603fold
sil! 1600,1604fold
sil! 1607,1608fold
sil! 1612,1614fold
sil! 1610,1616fold
sil! 1618,1619fold
sil! 1609,1622fold
sil! 1625,1626fold
sil! 1627,1632fold
sil! 1634,1639fold
sil! 1643,1644fold
sil! 1648,1652fold
sil! 1654,1655fold
sil! 1659,1660fold
sil! 1658,1661fold
sil! 1657,1662fold
sil! 1670,1671fold
sil! 1669,1672fold
sil! 1668,1673fold
sil! 1680,1690fold
sil! 1698,1700fold
sil! 1697,1701fold
sil! 1696,1702fold
sil! 1695,1703fold
sil! 1709,1715fold
sil! 1718,1719fold
sil! 1735,1736fold
sil! 1741,1742fold
sil! 1750,1752fold
sil! 1740,1752fold
sil! 1755,1760fold
sil! 1764,1766fold
sil! 1768,1769fold
sil! 1770,1777fold
sil! 1779,1789fold
sil! 1792,1793fold
sil! 1791,1802fold
sil! 1804,1807fold
sil! 1809,1816fold
sil! 1817,1825fold
sil! 1827,1837fold
sil! 1840,1846fold
sil! 1848,1854fold
sil! 1857,1865fold
sil! 1866,1874fold
sil! 1879,1884fold
sil! 1876,1884fold
sil! 1886,1893fold
sil! 1896,1898fold
sil! 1908,1909fold
sil! 1912,1913fold
sil! 1915,1916fold
sil! 1991,1992fold
sil! 1990,1993fold
sil! 1995,1996fold
sil! 1997,2014fold
sil! 2036,2037fold
sil! 2019,2041fold
sil! 2046,2047fold
sil! 2045,2048fold
sil! 2050,2051fold
sil! 2067,2090fold
sil! 2052,2091fold
sil! 2105,2106fold
sil! 2107,2108fold
sil! 2099,2121fold
sil! 2127,2137fold
sil! 2146,2147fold
sil! 2141,2152fold
sil! 2154,2163fold
sil! 2165,2174fold
sil! 2179,2188fold
sil! 2205,2206fold
sil! 2211,2213fold
sil! 2240,2251fold
sil! 2255,2266fold
sil! 1074,2270fold
let &fdl = &fdl
1074
sil! normal! zo
let s:l = 1081 - ((18 * winheight(0) + 19) / 38)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 1081
normal! 09|
tabnext
edit src/win32_njin.c
argglobal
balt src/strops.c
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 11,59fold
sil! 63,67fold
sil! 92,93fold
sil! 91,94fold
sil! 103,105fold
sil! 113,115fold
sil! 120,121fold
sil! 126,127fold
sil! 137,138fold
sil! 139,140fold
sil! 135,141fold
sil! 122,143fold
sil! 146,150fold
sil! 154,155fold
sil! 153,156fold
sil! 159,161fold
sil! 174,175fold
sil! 176,179fold
sil! 172,180fold
sil! 169,182fold
sil! 183,184fold
sil! 167,185fold
sil! 186,187fold
sil! 164,189fold
sil! 197,198fold
sil! 195,201fold
sil! 202,203fold
sil! 192,205fold
sil! 208,209fold
sil! 224,226fold
sil! 222,227fold
sil! 230,232fold
sil! 251,253fold
sil! 258,265fold
sil! 256,267fold
sil! 254,269fold
sil! 282,288fold
sil! 292,301fold
sil! 305,309fold
sil! 273,311fold
sil! 336,343fold
sil! 351,352fold
sil! 353,354fold
sil! 371,372fold
sil! 374,375fold
sil! 376,377fold
sil! 373,378fold
sil! 368,379fold
sil! 380,381fold
sil! 386,391fold
sil! 316,393fold
sil! 396,397fold
sil! 398,400fold
sil! 403,406fold
sil! 409,411fold
sil! 414,416fold
sil! 422,424fold
sil! 420,425fold
sil! 431,432fold
sil! 434,435fold
sil! 428,437fold
sil! 449,450fold
sil! 448,454fold
sil! 455,458fold
sil! 440,460fold
sil! 467,468fold
sil! 479,481fold
sil! 484,491fold
sil! 482,491fold
sil! 492,494fold
sil! 495,497fold
sil! 498,500fold
sil! 501,503fold
sil! 504,506fold
sil! 507,509fold
sil! 510,512fold
sil! 513,515fold
sil! 516,518fold
sil! 519,521fold
sil! 522,524fold
sil! 525,527fold
sil! 528,530fold
sil! 533,534fold
sil! 531,536fold
sil! 539,541fold
sil! 543,544fold
sil! 542,545fold
sil! 478,546fold
sil! 474,547fold
sil! 549,551fold
sil! 466,552fold
sil! 465,553fold
sil! 463,554fold
sil! 557,582fold
sil! 585,588fold
sil! 593,595fold
sil! 607,610fold
sil! 613,621fold
sil! 624,625fold
sil! 591,632fold
sil! 584,634fold
sil! 643,645fold
sil! 638,649fold
sil! 696,700fold
sil! 702,703fold
sil! 711,713fold
sil! 734,737fold
sil! 746,748fold
sil! 753,755fold
sil! 768,769fold
sil! 778,779fold
sil! 785,786fold
sil! 803,804fold
sil! 819,822fold
sil! 840,841fold
sil! 811,841fold
sil! 842,844fold
sil! 806,845fold
sil! 852,854fold
sil! 856,857fold
sil! 859,860fold
sil! 862,869fold
sil! 878,880fold
sil! 882,888fold
sil! 889,890fold
sil! 904,905fold
sil! 914,943fold
sil! 945,970fold
sil! 848,971fold
sil! 777,972fold
sil! 776,974fold
sil! 975,977fold
sil! 728,978fold
sil! 979,981fold
sil! 721,982fold
sil! 983,985fold
sil! 661,987fold
let &fdl = &fdl
let s:l = 897 - ((18 * winheight(0) + 19) / 38)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 897
normal! 025|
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
sil! 54,76fold
sil! 119,121fold
sil! 93,133fold
sil! 87,134fold
sil! 84,139fold
sil! 79,146fold
sil! 152,153fold
sil! 155,157fold
sil! 159,161fold
sil! 166,167fold
sil! 165,168fold
sil! 170,171fold
sil! 180,181fold
sil! 182,183fold
sil! 193,194fold
sil! 149,201fold
sil! 209,210fold
sil! 208,211fold
sil! 213,214fold
sil! 233,234fold
sil! 204,245fold
sil! 253,255fold
sil! 265,269fold
sil! 248,280fold
sil! 283,325fold
sil! 329,332fold
sil! 327,334fold
sil! 345,347fold
sil! 337,350fold
let &fdl = &fdl
let s:l = 319 - ((34 * winheight(0) + 19) / 38)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 319
normal! 041|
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
let s:l = 97 - ((20 * winheight(0) + 19) / 38)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 97
normal! 014|
tabnext
edit resources/shaders/gamma.glsl
let s:save_splitbelow = &splitbelow
let s:save_splitright = &splitright
set splitbelow splitright
wincmd _ | wincmd |
vsplit
wincmd _ | wincmd |
vsplit
2wincmd h
wincmd _ | wincmd |
split
1wincmd k
wincmd w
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
exe '1resize ' . ((&lines * 19 + 20) / 41)
exe 'vert 1resize ' . ((&columns * 84 + 127) / 254)
exe '2resize ' . ((&lines * 18 + 20) / 41)
exe 'vert 2resize ' . ((&columns * 84 + 127) / 254)
exe 'vert 3resize ' . ((&columns * 84 + 127) / 254)
exe 'vert 4resize ' . ((&columns * 84 + 127) / 254)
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
sil! 2,6fold
sil! 9,13fold
let &fdl = &fdl
let s:l = 1 - ((0 * winheight(0) + 9) / 19)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 1
normal! 0
wincmd w
argglobal
if bufexists(fnamemodify("resources/shaders/lighting.types.glsl", ":p")) | buffer resources/shaders/lighting.types.glsl | else | edit resources/shaders/lighting.types.glsl | endif
if &buftype ==# 'terminal'
  silent file resources/shaders/lighting.types.glsl
endif
balt resources/shaders/light.frag.glsl
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 1,7fold
sil! 10,14fold
sil! 17,21fold
sil! 24,31fold
let &fdl = &fdl
let s:l = 1 - ((0 * winheight(0) + 9) / 18)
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
setlocal foldmethod=manual
setlocal foldexpr=0
setlocal foldmarker={{{,}}}
setlocal foldignore=#
setlocal foldlevel=99
setlocal foldminlines=1
setlocal foldnestmax=20
setlocal foldenable
silent! normal! zE
sil! 36,39fold
sil! 21,42fold
let &fdl = &fdl
let s:l = 28 - ((22 * winheight(0) + 19) / 38)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 28
normal! 05|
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
let s:l = 1 - ((0 * winheight(0) + 19) / 38)
if s:l < 1 | let s:l = 1 | endif
keepjumps exe s:l
normal! zt
keepjumps 1
normal! 0
wincmd w
exe '1resize ' . ((&lines * 19 + 20) / 41)
exe 'vert 1resize ' . ((&columns * 84 + 127) / 254)
exe '2resize ' . ((&lines * 18 + 20) / 41)
exe 'vert 2resize ' . ((&columns * 84 + 127) / 254)
exe 'vert 3resize ' . ((&columns * 84 + 127) / 254)
exe 'vert 4resize ' . ((&columns * 84 + 127) / 254)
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
let s:l = 11 - ((6 * winheight(0) + 19) / 38)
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
sil! 14,20fold
sil! 45,46fold
sil! 62,63fold
sil! 61,64fold
sil! 49,66fold
sil! 72,73fold
sil! 69,80fold
sil! 84,87fold
sil! 97,99fold
sil! 105,108fold
sil! 111,115fold
sil! 118,121fold
sil! 100,124fold
sil! 127,129fold
sil! 130,132fold
sil! 135,137fold
sil! 83,147fold
sil! 150,153fold
sil! 156,160fold
sil! 164,169fold
sil! 163,172fold
sil! 175,176fold
sil! 179,181fold
sil! 184,188fold
sil! 197,199fold
sil! 196,201fold
sil! 193,203fold
let &fdl = &fdl
let s:l = 118 - ((20 * winheight(0) + 19) / 38)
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
