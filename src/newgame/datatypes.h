#pragma once
#include <memory>
#include <vu/datatypes/Array.h>
#include <vu/datatypes/EnumStringMapping.h>
#include <vu/datatypes/Vec.h>

using Coordinate = vu::Vec2i;
using Size = vu::Vec2i;
using Id = int;
VU_MAKE_ENUM(Terrain, DEFAULT, HILL, FOREST, MOUNTAIN, WATER, SIZE)
VU_MAKE_ENUM(Sorting, RANDOM, NEAREST, FARTHEST)
VU_MAKE_ENUM(Team, TEAM_1, TEAM_2, DEAD, SIZE)
using Penalty = int;
using Distance = int;
using Time = long;

using TerrainPenalty = vu::Array<Penalty, Terrain::SIZE>;
using TeamPenalty = vu::Array<Penalty, Team::SIZE>;

template <typename T> using ptr = std::unique_ptr<T>;
#define make_ptr std::make_unique
