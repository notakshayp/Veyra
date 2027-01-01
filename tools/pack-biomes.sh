#!/bin/sh
# Input is the 1K JPG Diffuse, nor_gl and Rough maps named in Surfaces.txt.
# Repack offline. Runtime needs neither the JPEG decoder nor extra samplers.
set -eu
src=${1:?Supply directory of 1K maps}
dst=${2:-assets/soil}
mkdir -p "$dst"
for m in pine_bark bark_brown_02 forest_ground_06;do
  n=512;[ "$m" != forest_ground_06 ] || n=1024
  decode() {
    ffmpeg -nostdin -v error -i "$src/$m-$1.jpg" -vf "scale=$n:$n:flags=lanczos,format=rgb24" -frames:v 1 -f rawvideo -
  }
  if [ "$n" = 512 ];then
    # Bark fits the existing procedural atlas. Keep luminance and slopes
    # and replace procedural height with measured microsurface roughness.
    { decode Diffuse;decode nor_gl;decode Rough; } | perl -e '
      use strict;my $n=512*512;local $/;my $s=<STDIN>;
      die "invalid bark inputs" unless length($s)==9*$n;
      for(my $i=0;$i<$n*3;$i+=3){
        my ($r,$g,$b)=unpack("C3",substr($s,$i,3));
        print chr(int(.299*$r+.587*$g+.114*$b+.5)),substr($s,3*$n+$i,2),substr($s,6*$n+$i,1);
      }' > "$dst/$m.rgba"
  else
    decode Diffuse > "$dst/${m}_diff.rgb"
    { decode nor_gl;decode Rough; } | perl -e '
      use strict;my $n=1024*1024;local $/;my $s=<STDIN>;
      die "invalid ground inputs" unless length($s)==6*$n;
      for(my $i=0;$i<$n*3;$i+=3){print substr($s,$i,2),substr($s,3*$n+$i,1)}' > "$dst/${m}_nr.rgb"
  fi
done
