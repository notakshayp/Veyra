set -e
for f in shaders/*.vert shaders/*.frag; do
 (echo '#version 410 core'; case $f in *.frag) echo '#define PIXELS';; esac; cat shaders/common.glsl "$f") > build/test.${f##*.}
 glslc --target-env=opengl -fauto-map-locations -fauto-bind-uniforms build/test.${f##*.} -o build/test.spv || { echo "$f"; exit 1; }
done
