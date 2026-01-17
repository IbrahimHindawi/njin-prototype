# njinn
## synopsis
C Game Engine for a Roguelike ARPG game <Working Title>.

## build commands
requires: msvc cl compiler
```
scripts\build.bat -mb
scripts\build.bat -mc
scripts\build.bat -b
scripts\build.bat -cr
```

## assets pipeline
requires: rclone
```
rclone config
new remote: n
name: dropbox
type: 14
autoconfig: y
```
to test: `rclone lsd dropbox:`
pull: `rclone copy dropbox:njin_assets C:\devel\njin_assets --progress`
push: `rclone copy C:\devel\njin_assets dropbox:njin_assets --progress`

