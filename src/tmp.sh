eval 'set +o history' 2>/dev/null || setopt HIST_IGNORE_SPACE 2>/dev/null
 touch ~/.gitcookies
 chmod 0600 ~/.gitcookies

 git config --global http.cookiefile ~/.gitcookies

 tr , \\t <<\__END__ >>~/.gitcookies
chromium.googlesource.com,FALSE,/,TRUE,2147483647,o,git-hao.a.xu.intel.com=1//01JzBBL7IJ5hcCgYIARAAGAESNwF-L9Ir6b8vj97goIpNO5ggG1RZ8Kiv3dPMa4G-rkBLP771kiFGFYEYoHfmsJU4JagbHDI_yiA
chromium-review.googlesource.com,FALSE,/,TRUE,2147483647,o,git-hao.a.xu.intel.com=1//01JzBBL7IJ5hcCgYIARAAGAESNwF-L9Ir6b8vj97goIpNO5ggG1RZ8Kiv3dPMa4G-rkBLP771kiFGFYEYoHfmsJU4JagbHDI_yiA
__END__
eval 'set -o history' 2>/dev/null || unsetopt HIST_IGNORE_SPACE 2>/dev/null

