/*******************************************************************************
* genterp [config]                                                   cfg_biome.h
*
*   The biome table: which biomes are built, and each one's row of values --
* its ground colors, its roughness, its snow line, how thickly each prop
* grows on it.
*
*   ONE KNOB A BIOME. A table cannot be a row's default -- a row has one
* default, and a biome's is per biome -- so each built biome's values are
* bound from PROGRAM when the djin registers (and again whenever it is
* cleared), read from its _TABLE knob: `key=value` pairs, separated by
* spaces. A file, the environment, the command line or the console then
* overrides any one of them: `biome.forest.tree=0.9`. A key a table leaves
* out reads the row's default.
*
*   targets:  world/biome.h -> the djin `biome`
*   requires: cfg_genterp.h
*
*
* path:      /inc/genterp/config/c/world/cfg_biome.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.12
*******************************************************************************/

#ifndef GENTERP_CONFIG_C_WORLD_CFG_BIOME_H
#define GENTERP_CONFIG_C_WORLD_CFG_BIOME_H 1

/*
TABLE OF CONTENTS
=================
1.  WHAT IS BUILT
    -------------
    1.  GT_CFG_BIOME_<NAME>
2.  TABLES
    ------
    1.  GT_CFG_BIOME_<NAME>_TABLE
*/

// genterp
#include "../../cfg_genterp.h"  // root


//==============================================================================
// 1.  WHAT IS BUILT
//==============================================================================

// 1.1.1
// GT_CFG_BIOME_<NAME>
//   brief: 1 builds the biome; 0 rules it but leaves it out, so naming it is
// refused by name (POLICY_REJECTED). Volcanic land is ruled and left out by
// default: it is the knob-and-option pattern's own example, and its lava
// wants a view that glows.
#ifndef GT_CFG_BIOME_PLAINS
    #define GT_CFG_BIOME_PLAINS 1
#endif
#ifndef GT_CFG_BIOME_FOREST
    #define GT_CFG_BIOME_FOREST 1
#endif
#ifndef GT_CFG_BIOME_DESERT
    #define GT_CFG_BIOME_DESERT 1
#endif
#ifndef GT_CFG_BIOME_FOOTHILLS
    #define GT_CFG_BIOME_FOOTHILLS 1
#endif
#ifndef GT_CFG_BIOME_ALPINE
    #define GT_CFG_BIOME_ALPINE 1
#endif
#ifndef GT_CFG_BIOME_TUNDRA
    #define GT_CFG_BIOME_TUNDRA 1
#endif
#ifndef GT_CFG_BIOME_SWAMP
    #define GT_CFG_BIOME_SWAMP 1
#endif
#ifndef GT_CFG_BIOME_SAVANNA
    #define GT_CFG_BIOME_SAVANNA 1
#endif
#ifndef GT_CFG_BIOME_MESA
    #define GT_CFG_BIOME_MESA 1
#endif
#ifndef GT_CFG_BIOME_VOLCANIC
    #define GT_CFG_BIOME_VOLCANIC 0
#endif

#if !D_CFG_IS_ON(GT_CFG_BIOME_PLAINS) && !D_CFG_IS_OFF(GT_CFG_BIOME_PLAINS)
    #error "GT_CFG_BIOME_PLAINS must be 0 or 1"
#endif
#if !D_CFG_IS_ON(GT_CFG_BIOME_FOREST) && !D_CFG_IS_OFF(GT_CFG_BIOME_FOREST)
    #error "GT_CFG_BIOME_FOREST must be 0 or 1"
#endif
#if !D_CFG_IS_ON(GT_CFG_BIOME_DESERT) && !D_CFG_IS_OFF(GT_CFG_BIOME_DESERT)
    #error "GT_CFG_BIOME_DESERT must be 0 or 1"
#endif
#if !D_CFG_IS_ON(GT_CFG_BIOME_FOOTHILLS) && \
    !D_CFG_IS_OFF(GT_CFG_BIOME_FOOTHILLS)
    #error "GT_CFG_BIOME_FOOTHILLS must be 0 or 1"
#endif
#if !D_CFG_IS_ON(GT_CFG_BIOME_ALPINE) && !D_CFG_IS_OFF(GT_CFG_BIOME_ALPINE)
    #error "GT_CFG_BIOME_ALPINE must be 0 or 1"
#endif
#if !D_CFG_IS_ON(GT_CFG_BIOME_TUNDRA) && !D_CFG_IS_OFF(GT_CFG_BIOME_TUNDRA)
    #error "GT_CFG_BIOME_TUNDRA must be 0 or 1"
#endif
#if !D_CFG_IS_ON(GT_CFG_BIOME_SWAMP) && !D_CFG_IS_OFF(GT_CFG_BIOME_SWAMP)
    #error "GT_CFG_BIOME_SWAMP must be 0 or 1"
#endif
#if !D_CFG_IS_ON(GT_CFG_BIOME_SAVANNA) && !D_CFG_IS_OFF(GT_CFG_BIOME_SAVANNA)
    #error "GT_CFG_BIOME_SAVANNA must be 0 or 1"
#endif
#if !D_CFG_IS_ON(GT_CFG_BIOME_MESA) && !D_CFG_IS_OFF(GT_CFG_BIOME_MESA)
    #error "GT_CFG_BIOME_MESA must be 0 or 1"
#endif
#if !D_CFG_IS_ON(GT_CFG_BIOME_VOLCANIC) && \
    !D_CFG_IS_OFF(GT_CFG_BIOME_VOLCANIC)
    #error "GT_CFG_BIOME_VOLCANIC must be 0 or 1"
#endif


//==============================================================================
// 2.  TABLES
//==============================================================================
//   Keys: ground, ground_alt, ground_light, cliff (colors); roughness (relief
// multiplier); ridge (0 to 1: how much of its relief is ridged); snow_line;
// densities, the chance a cell grows one: tree, pine, bush, flower, rock,
// cactus, reed; and features, the weight of each landform the feature stage
// grows there, kind:weight separated by commas.

// 2.1.1
// GT_CFG_BIOME_<NAME>_TABLE
//   brief: a biome's row of values, bound from PROGRAM.
#ifndef GT_CFG_BIOME_PLAINS_TABLE
    #define GT_CFG_BIOME_PLAINS_TABLE                                          \
        "ground=#a9cc72 ground_alt=#94bf62 ground_light=#c2d888 "              \
        "cliff=#9c9378 roughness=0.55 tree=0.06 bush=0.12 flower=0.16 "        \
        "rock=0.02 reed=0.01 "                                                 \
        "features=hill:1.2,pond:1,lake:0.5,river:0.8,valley:0.4,island:0.3"
#endif
#ifndef GT_CFG_BIOME_FOREST_TABLE
    #define GT_CFG_BIOME_FOREST_TABLE                                          \
        "ground=#679f52 ground_alt=#548c46 ground_light=#78ad5c "              \
        "cliff=#7d7563 roughness=0.85 tree=0.72 pine=0.3 bush=0.08 rock=0.03 " \
        "reed=0.02 "                                                           \
        "features=pond:1.4,lake:0.8,river:1,valley:0.6,hill:0.8,marsh:0.3,"    \
        "island:0.3"
#endif
#ifndef GT_CFG_BIOME_DESERT_TABLE
    #define GT_CFG_BIOME_DESERT_TABLE                                          \
        "ground=#e6c98c ground_alt=#d9b676 ground_light=#eed9a4 "              \
        "cliff=#c98d5e roughness=0.8 cactus=0.07 rock=0.07 "                   \
        "features=dunes:1.2,mesa:0.8,butte:1.2,canyon:0.6,crater:0.3,"         \
        "pond:0.25"
#endif
#ifndef GT_CFG_BIOME_FOOTHILLS_TABLE
    #define GT_CFG_BIOME_FOOTHILLS_TABLE                                       \
        "ground=#a0b26a ground_alt=#8ea25d ground_light=#b4bb7c "              \
        "cliff=#8f8678 roughness=1.35 pine=0.26 tree=0.05 rock=0.12 "          \
        "bush=0.05 "                                                           \
        "features=hill:1.4,valley:0.8,ridge:0.8,river:0.8,lake:0.5,"           \
        "plateau:0.4"
#endif
#ifndef GT_CFG_BIOME_ALPINE_TABLE
    #define GT_CFG_BIOME_ALPINE_TABLE                                          \
        "ground=#8e8c87 ground_alt=#7d7b76 ground_light=#a3a099 "              \
        "cliff=#77736d roughness=2.3 ridge=1 snow_line=13 pine=0.14 rock=0.2 " \
        "features=peak:1.2,glacier:1,ridge:1,lake:0.6,valley:0.6,river:0.6"
#endif
#ifndef GT_CFG_BIOME_TUNDRA_TABLE
    #define GT_CFG_BIOME_TUNDRA_TABLE                                          \
        "ground=#b9c4c0 ground_alt=#a7b4b0 ground_light=#cdd6d2 "              \
        "cliff=#8d9592 roughness=0.7 snow_line=9 rock=0.08 pine=0.03 "         \
        "bush=0.04 reed=0.02 "                                                 \
        "features=lake:1,pond:1.4,glacier:0.4,crater:0.2,hill:0.6"
#endif
#ifndef GT_CFG_BIOME_SWAMP_TABLE
    #define GT_CFG_BIOME_SWAMP_TABLE                                           \
        "ground=#6f8a5a ground_alt=#5e7a4c ground_light=#80996a "              \
        "cliff=#6b6a55 roughness=0.35 tree=0.25 bush=0.2 flower=0.05 "         \
        "reed=0.12 features=marsh:1.6,pond:1.6,river:0.6,lake:0.4,island:0.2"
#endif
#ifndef GT_CFG_BIOME_SAVANNA_TABLE
    #define GT_CFG_BIOME_SAVANNA_TABLE                                         \
        "ground=#c9c27a ground_alt=#bdb46b ground_light=#d8d08e "              \
        "cliff=#a89270 roughness=0.6 tree=0.05 bush=0.1 flower=0.04 "          \
        "rock=0.03 "                                                           \
        "features=hill:0.8,butte:0.5,pond:0.6,river:0.5,crater:0.2,"           \
        "island:0.2"
#endif
#ifndef GT_CFG_BIOME_MESA_TABLE
    #define GT_CFG_BIOME_MESA_TABLE                                            \
        "ground=#c98a5a ground_alt=#b8784c ground_light=#d89c6c "              \
        "cliff=#9c5a3c roughness=1.6 ridge=0.4 cactus=0.04 rock=0.1 "          \
        "features=mesa:1.6,butte:1.6,canyon:1,plateau:0.6,dunes:0.3"
#endif
#ifndef GT_CFG_BIOME_VOLCANIC_TABLE
    #define GT_CFG_BIOME_VOLCANIC_TABLE                                        \
        "ground=#4a4644 ground_alt=#3c3836 ground_light=#5a5452 "              \
        "cliff=#8a3a24 roughness=2 ridge=0.8 rock=0.3 "                        \
        "features=volcano:1.2,crater:1,ridge:0.6,lake:0.2"
#endif


#endif  // GENTERP_CONFIG_C_WORLD_CFG_BIOME_H
