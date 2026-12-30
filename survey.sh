set -e
clang++ -O3 -std=c++17 src/survey.cpp -o build/survey
build/survey
ffmpeg -hide_banner -loglevel error -i build/map.ppm -q:v 2 -y build/map.jpg
