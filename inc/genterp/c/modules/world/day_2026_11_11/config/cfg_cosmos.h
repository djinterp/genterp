/*******************************************************************************
* genterp [config]                                                  cfg_cosmos.h
*
*   The cosmos djin's defaults: the land wrapped onto worlds in space. A
* course is one planet and its moons, one star system with a world for each
* area, or many systems along a galaxy's arms; around the worlds that hold
* the course stand stars, scenery planets, giants and their rings, moons,
* asteroid belts and comets, every one placed on an orbit.
*
*   targets:  world/world.h -> the djin `cosmos`
*   requires: cfg_genterp.h
*
*
* path:      /inc/genterp/c/modules/world/day_2026_11_11/config/cfg_cosmos.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.11.11
*******************************************************************************/

#ifndef GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_COSMOS_H
#define GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_COSMOS_H 1

#include "../names.h"  // the day's names, apart from today's

/*
TABLE OF CONTENTS
=================
1.  FORM
    ----
    1.  GT_CFG_COSMOS_FORM
    2.  GT_CFG_COSMOS_SEED .. GT_CFG_COSMOS_ARMS
2.  WORLDS THAT HOLD THE COURSE
    ---------------------------
    1.  GT_CFG_COSMOS_HOLDER
    2.  GT_CFG_COSMOS_RADIUS .. GT_CFG_COSMOS_LATITUDE
    3.  GT_CFG_COSMOS_TESSELLATION .. GT_CFG_COSMOS_RELIEF
3.  THE WILDS
    ---------
    1.  GT_CFG_COSMOS_OCEAN .. GT_CFG_COSMOS_CRATERS
4.  SYSTEMS
    -------
    1.  GT_CFG_COSMOS_STAR .. GT_CFG_COSMOS_BINARY
    2.  GT_CFG_COSMOS_PLANETS .. GT_CFG_COSMOS_SCENERY
5.  ORBITS
    ------
    1.  GT_CFG_COSMOS_FIRST_ORBIT .. GT_CFG_COSMOS_DAY
6.  LANDING
    -------
    1.  GT_CFG_COSMOS_GATES .. GT_CFG_COSMOS_LANE_STEP
*/

// genterp
#include "../../../../../config/cfg_genterp.h"  // root


//==============================================================================
// 1.  FORM
//==============================================================================

// 1.1.1
// GT_CFG_COSMOS_FORM
//   brief: what the course is in space: 0 planet (one world and its moons),
// 1 system (one star, a world for each area), 2 systems (many stars, the
// areas shared among them).
#ifndef GT_CFG_COSMOS_FORM
    #define GT_CFG_COSMOS_FORM 0
#endif
#if (GT_CFG_COSMOS_FORM < 0) || (GT_CFG_COSMOS_FORM > 2)
    #error "GT_CFG_COSMOS_FORM must be 0, 1 or 2"
#endif

// 1.1.2
// GT_CFG_COSMOS_SEED / _GROUP / _SYSTEMS / _SYSTEM / _SPREAD / _ARMS
//   brief: the cosmos's own seed (-1: the world's); how the systems form
// groups areas -- 0 by tier, 1 an area each, 2 into _SYSTEMS systems in
// course order; an area's own system (-1: as grouped); the distance between
// neighbouring systems; and the galaxy's spiral arms they lie along (0:
// scattered).
#ifndef GT_CFG_COSMOS_SEED
    #define GT_CFG_COSMOS_SEED -1
#endif
#ifndef GT_CFG_COSMOS_GROUP
    #define GT_CFG_COSMOS_GROUP 0
#endif
#if (GT_CFG_COSMOS_GROUP < 0) || (GT_CFG_COSMOS_GROUP > 2)
    #error "GT_CFG_COSMOS_GROUP must be 0, 1 or 2"
#endif
#ifndef GT_CFG_COSMOS_SYSTEMS
    #define GT_CFG_COSMOS_SYSTEMS 3
#endif
#if (GT_CFG_COSMOS_SYSTEMS < 1) || (GT_CFG_COSMOS_SYSTEMS > 64)
    #error "GT_CFG_COSMOS_SYSTEMS must be between 1 and 64"
#endif
#ifndef GT_CFG_COSMOS_SYSTEM
    #define GT_CFG_COSMOS_SYSTEM -1
#endif
#ifndef GT_CFG_COSMOS_SPREAD
    #define GT_CFG_COSMOS_SPREAD 24000.0
#endif
#ifndef GT_CFG_COSMOS_ARMS
    #define GT_CFG_COSMOS_ARMS 2
#endif
#if (GT_CFG_COSMOS_ARMS < 0) || (GT_CFG_COSMOS_ARMS > 8)
    #error "GT_CFG_COSMOS_ARMS must be between 0 and 8"
#endif


//==============================================================================
// 2.  WORLDS THAT HOLD THE COURSE
//==============================================================================

// 2.1.1
// GT_CFG_COSMOS_HOLDER
//   brief: what holds an area's land: 0 auto (the planet in the planet
// form, a planet of its own otherwise), 1 a planet, 2 a moon -- of the
// planet, or of the world before it in course order.
#ifndef GT_CFG_COSMOS_HOLDER
    #define GT_CFG_COSMOS_HOLDER 0
#endif
#if (GT_CFG_COSMOS_HOLDER < 0) || (GT_CFG_COSMOS_HOLDER > 2)
    #error "GT_CFG_COSMOS_HOLDER must be 0, 1 or 2"
#endif

// 2.1.2
// GT_CFG_COSMOS_RADIUS / _COVERAGE / _LATITUDE
//   brief: a world's radius, in world units (a moon's is _MOON_SIZE of it);
// how far from its center the land reaches round the sphere, in degrees
// (180: all the way to the far side); and the latitude the land's center
// stands at.
#ifndef GT_CFG_COSMOS_RADIUS
    #define GT_CFG_COSMOS_RADIUS 90.0
#endif
#ifndef GT_CFG_COSMOS_COVERAGE
    #define GT_CFG_COSMOS_COVERAGE 115.0
#endif
#ifndef GT_CFG_COSMOS_LATITUDE
    #define GT_CFG_COSMOS_LATITUDE 18.0
#endif

// 2.1.3
// GT_CFG_COSMOS_TESSELLATION / _RESOLUTION / _DETAIL / _RELIEF
//   brief: what a world is made of: 0 hex (a Goldberg sphere: hexagons and
// twelve pentagons), 1 quad (a cube-sphere's squares), 2 voxel (a shell of
// cubes), 3 points (a Fibonacci sphere's dots); its frequency (0: fitted to
// the land, _DETAIL facets for each land cell); and a land height unit as a
// share of the world's radius.
#ifndef GT_CFG_COSMOS_TESSELLATION
    #define GT_CFG_COSMOS_TESSELLATION 0
#endif
#if (GT_CFG_COSMOS_TESSELLATION < 0) || (GT_CFG_COSMOS_TESSELLATION > 3)
    #error "GT_CFG_COSMOS_TESSELLATION must be 0, 1, 2 or 3"
#endif
#ifndef GT_CFG_COSMOS_RESOLUTION
    #define GT_CFG_COSMOS_RESOLUTION 0
#endif
#if (GT_CFG_COSMOS_RESOLUTION < 0) || (GT_CFG_COSMOS_RESOLUTION > 512)
    #error "GT_CFG_COSMOS_RESOLUTION must be between 0 and 512"
#endif
#ifndef GT_CFG_COSMOS_DETAIL
    #define GT_CFG_COSMOS_DETAIL 1.0
#endif
#ifndef GT_CFG_COSMOS_RELIEF
    #define GT_CFG_COSMOS_RELIEF 0.006
#endif


//==============================================================================
// 3.  THE WILDS
//==============================================================================

// 3.1.1
// GT_CFG_COSMOS_OCEAN / _ROUGHNESS / _FREQUENCY / _OCTAVES / _ICE / _BLEND
// / _CRATERS
//   brief: beyond the land, a world is generated: the share of it under sea;
// its relief, in land height units; how finely it varies; the octaves of
// its noise; the latitude past which its ground is ice; the degrees past
// the land's edge over which it rises from the sea to its own height; and
// how cratered a barren world is.
#ifndef GT_CFG_COSMOS_OCEAN
    #define GT_CFG_COSMOS_OCEAN 0.55
#endif
#ifndef GT_CFG_COSMOS_ROUGHNESS
    #define GT_CFG_COSMOS_ROUGHNESS 9.0
#endif
#ifndef GT_CFG_COSMOS_FREQUENCY
    #define GT_CFG_COSMOS_FREQUENCY 1.7
#endif
#ifndef GT_CFG_COSMOS_OCTAVES
    #define GT_CFG_COSMOS_OCTAVES 5
#endif
#if (GT_CFG_COSMOS_OCTAVES < 1) || (GT_CFG_COSMOS_OCTAVES > 8)
    #error "GT_CFG_COSMOS_OCTAVES must be between 1 and 8"
#endif
#ifndef GT_CFG_COSMOS_ICE
    #define GT_CFG_COSMOS_ICE 66.0
#endif
#ifndef GT_CFG_COSMOS_BLEND
    #define GT_CFG_COSMOS_BLEND 14.0
#endif
#ifndef GT_CFG_COSMOS_CRATERS
    #define GT_CFG_COSMOS_CRATERS 0.45
#endif


//==============================================================================
// 4.  SYSTEMS
//==============================================================================

// 4.1.1
// GT_CFG_COSMOS_STAR / _STAR_RADIUS / _BINARY
//   brief: a system's star: 0 auto (drawn from the seed), 1 red, 2 orange,
// 3 yellow, 4 white, 5 blue; a yellow star's radius, the others scaled from
// it; and the chance a system's star is a pair.
#ifndef GT_CFG_COSMOS_STAR
    #define GT_CFG_COSMOS_STAR 0
#endif
#if (GT_CFG_COSMOS_STAR < 0) || (GT_CFG_COSMOS_STAR > 5)
    #error "GT_CFG_COSMOS_STAR must be between 0 and 5"
#endif
#ifndef GT_CFG_COSMOS_STAR_RADIUS
    #define GT_CFG_COSMOS_STAR_RADIUS 70.0
#endif
#ifndef GT_CFG_COSMOS_BINARY
    #define GT_CFG_COSMOS_BINARY 0.2
#endif

// 4.1.2
// GT_CFG_COSMOS_PLANETS / _GIANTS / _RINGS / _MOONS / _MOON_SIZE / _BELTS
// / _ASTEROIDS / _COMETS / _SCENERY
//   brief: the scenery: planets in each system beside the course's; the
// share of them that are giants; the chance a giant wears rings; moons
// about each world; a moon's size, as a share of its planet's; asteroid
// belts in each system, and the asteroids in each; comets in each system;
// and the frequency scenery worlds are tessellated at.
#ifndef GT_CFG_COSMOS_PLANETS
    #define GT_CFG_COSMOS_PLANETS 4
#endif
#if (GT_CFG_COSMOS_PLANETS < 0) || (GT_CFG_COSMOS_PLANETS > 16)
    #error "GT_CFG_COSMOS_PLANETS must be between 0 and 16"
#endif
#ifndef GT_CFG_COSMOS_GIANTS
    #define GT_CFG_COSMOS_GIANTS 0.5
#endif
#ifndef GT_CFG_COSMOS_RINGS
    #define GT_CFG_COSMOS_RINGS 0.6
#endif
#ifndef GT_CFG_COSMOS_MOONS
    #define GT_CFG_COSMOS_MOONS 2
#endif
#if (GT_CFG_COSMOS_MOONS < 0) || (GT_CFG_COSMOS_MOONS > 12)
    #error "GT_CFG_COSMOS_MOONS must be between 0 and 12"
#endif
#ifndef GT_CFG_COSMOS_MOON_SIZE
    #define GT_CFG_COSMOS_MOON_SIZE 0.3
#endif
#ifndef GT_CFG_COSMOS_BELTS
    #define GT_CFG_COSMOS_BELTS 1
#endif
#if (GT_CFG_COSMOS_BELTS < 0) || (GT_CFG_COSMOS_BELTS > 4)
    #error "GT_CFG_COSMOS_BELTS must be between 0 and 4"
#endif
#ifndef GT_CFG_COSMOS_ASTEROIDS
    #define GT_CFG_COSMOS_ASTEROIDS 600
#endif
#if (GT_CFG_COSMOS_ASTEROIDS < 0) || (GT_CFG_COSMOS_ASTEROIDS > 20000)
    #error "GT_CFG_COSMOS_ASTEROIDS must be between 0 and 20000"
#endif
#ifndef GT_CFG_COSMOS_COMETS
    #define GT_CFG_COSMOS_COMETS 1
#endif
#if (GT_CFG_COSMOS_COMETS < 0) || (GT_CFG_COSMOS_COMETS > 16)
    #error "GT_CFG_COSMOS_COMETS must be between 0 and 16"
#endif
#ifndef GT_CFG_COSMOS_SCENERY
    #define GT_CFG_COSMOS_SCENERY 6
#endif
#if (GT_CFG_COSMOS_SCENERY < 1) || (GT_CFG_COSMOS_SCENERY > 64)
    #error "GT_CFG_COSMOS_SCENERY must be between 1 and 64"
#endif


//==============================================================================
// 5.  ORBITS
//==============================================================================

// 5.1.1
// GT_CFG_COSMOS_FIRST_ORBIT / _SPACING / _ECCENTRICITY / _INCLINATION
// / _TILT / _YEAR / _DAY
//   brief: the innermost orbit's radius, in world units, each further one
// _SPACING times the last; the most eccentric and the most inclined an
// orbit may be, in degrees; a world's axial tilt, in degrees; the seconds
// the first world of the course takes round its star (the others by
// Kepler's third law); and the seconds a world takes to turn (0: it keeps
// one face to what it circles).
#ifndef GT_CFG_COSMOS_FIRST_ORBIT
    #define GT_CFG_COSMOS_FIRST_ORBIT 520.0
#endif
#ifndef GT_CFG_COSMOS_SPACING
    #define GT_CFG_COSMOS_SPACING 1.42
#endif
#ifndef GT_CFG_COSMOS_ECCENTRICITY
    #define GT_CFG_COSMOS_ECCENTRICITY 0.06
#endif
#ifndef GT_CFG_COSMOS_INCLINATION
    #define GT_CFG_COSMOS_INCLINATION 4.0
#endif
#ifndef GT_CFG_COSMOS_TILT
    #define GT_CFG_COSMOS_TILT 18.0
#endif
#ifndef GT_CFG_COSMOS_YEAR
    #define GT_CFG_COSMOS_YEAR 480.0
#endif
#ifndef GT_CFG_COSMOS_DAY
    #define GT_CFG_COSMOS_DAY 150.0
#endif


//==============================================================================
// 6.  LANDING
//==============================================================================

// 6.1.1
// GT_CFG_COSMOS_GATES / _ALTITUDE / _LANE_STEP
//   brief: where a gate stands: 0 auto (on the ground in the planet form,
// in orbit otherwise), 1 in orbit, as a station, 2 on the ground; a
// station's height above its world, in radii; and the most a lane on the
// ground turns between two of its points, in degrees.
#ifndef GT_CFG_COSMOS_GATES
    #define GT_CFG_COSMOS_GATES 0
#endif
#if (GT_CFG_COSMOS_GATES < 0) || (GT_CFG_COSMOS_GATES > 2)
    #error "GT_CFG_COSMOS_GATES must be 0, 1 or 2"
#endif
#ifndef GT_CFG_COSMOS_ALTITUDE
    #define GT_CFG_COSMOS_ALTITUDE 0.32
#endif
#ifndef GT_CFG_COSMOS_LANE_STEP
    #define GT_CFG_COSMOS_LANE_STEP 1.5
#endif


#endif  // GENTERP_C_MODULES_WORLD_DAY_2026_11_11_CONFIG_CFG_COSMOS_H
