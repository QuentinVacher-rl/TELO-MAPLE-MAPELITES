#!/bin/bash


cd lib


echo "Downloading Gegelati library"

git clone https://github.com/gegelati/gegelati.git
cd gegelati
git checkout cf4d4baced51755136d7f4a440781f711570ceb5

# Fix the case of an include, which is an error on Linux
sed -i "s#selector/NoveltySearch.h#selector/noveltySearch.h#" gegelatilib/src/selector/noveltySearch.cpp


echo "Installing Gegelati library"

cd bin
cmake -DCODE_GEN=ON -DSKIP_DOXYGEN_BUILD=OFF -DBUILD_TESTING=OFF ..
cmake --build . -j 10 

cd ../../..