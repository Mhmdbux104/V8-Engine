#!/bin/bash
echo "We will create a sparse checkout of Chromium, containing only blinkpy \
pinned at a certain revision. Then symlink blinkpy to v8's third_party folder."
v8_root=$(git rev-parse --show-toplevel)
blinkpy_pin=$1
echo "V8 root is $v8_root"
(
    rm -fr $v8_root/third_party/blinkpy-sparse
    mkdir $v8_root/third_party/blinkpy-sparse
    cd $v8_root/third_party/blinkpy-sparse
    git init
    git sparse-checkout init --cone # to fetch only root files
    git sparse-checkout set third_party/blink/tools/blinkpy
    git remote add origin https://chromium.googlesource.com/chromium/src.git
    git fetch origin $blinkpy_pin --depth=1
    git reset --hard FETCH_HEAD
    ln -s $v8_root/third_party/blinkpy-sparse/third_party/blink/tools/blinkpy \
        $v8_root/third_party
)

echo "> Done!"
exit 0



