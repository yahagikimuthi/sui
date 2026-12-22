cd /workspaces/sui/include/use/shader

sudo glslangValidator -V common.frag -o ./binary/common_frag.spv
sudo glslangValidator -V fish.comp -o ./binary/fish_comp.spv
sudo glslangValidator -V fish.vert -o ./binary/fish_vert.spv
sudo glslangValidator -V hash.comp -o ./binary/hash_comp.spv
sudo glslangValidator -V sort.comp -o ./binary/sort_comp.spv
sudo glslangValidator -V std.vert -o ./binary/std_vert.spv

cd /workspaces/sui