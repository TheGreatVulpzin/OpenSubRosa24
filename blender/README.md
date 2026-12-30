# Sub Rosa models for Blender

The humans, the vehicles, the items and some city objects of Sub Rosa, ready for Blender. The humans have a rig and 13 outfits.

![The outfits](preview/outfits.jpg)

The models and the textures belong to Cryptic Sea. The license of this repository does not cover them.

## Open it

1. Open `sub_rosa.blend` with Blender 2.83 or later. The textures are inside the file.
2. For one model only, use File > Import > glTF 2.0 and select a file of the `glb` folder.

`textures` holds the same pictures as PNG files. `preview` holds a picture of each group.

## Dress the human

The collection `Human` has the armature `rig` and all the parts. In the Outliner, set the check box of a collection to show or hide a part:

| Collection | What is in it |
| --- | --- |
| `Outfits` | 13 outfits: two for each team, two for no team and one for a civilian |
| `Skins` | 8 skins, each with the head and the hands |
| `Eyes` | 3 colors |
| `Hair` | 4 colors |
| `Shoes`, `Sunglasses` | one each |

Show one outfit, one skin, one eye color and one hair color at a time.

To pose the human, select `rig` and press Ctrl+Tab. The rig has the 15 bones of the game. Each vertex follows one bone with a weight of 1, as in the game. Each `glb/human/human_*.glb` file is one human with one outfit.

## Paint a car

1. Select the body of the car.
2. In the Material tab, select another material: `paint_black`, `paint_blue`, `paint_gold`, `paint_red`, `paint_silver` or `paint_white`.

The wheels are objects of their own. Each one turns around its middle. The windows are one more object.

## Items

`items/*_loaded` is a gun with its magazine in place. The empty objects of a gun show the end of the barrel (`_muzzle`) and the grip (`_grip`). The bandage, the disks, the briefcase, the phones, the bills and the bullets are in the same folder.

## Axes and scale

One unit is one meter. In Blender the front of a model is +Y and up is +Z. An export to glTF with the default settings goes back to the axes of the game. The bone names stay as they are, so `tools/skin_convert.py` of [OverRosa](https://github.com/TheGreatVulpzin/OverRosa) finds them.

## What is not here

- Animations. The game moves the bodies with physics and has no clips.
- The page of the newspaper. The game draws it while it runs, so the newspaper is blank.
- The city, the buildings, the streets and the ground.
- The bogies of the train. The game has no model for them.
- The shine of the materials. The game keeps it in the alpha of its textures, and this pack drops it.

## Where the files come from

The game builds almost all of its models with code. `tools/blender_pack.py` builds a small program with the sources of this repository, and that program writes what the game draws. The tool then compares the human in Blender with the human of the game in a pose.

| Files | Source |
| --- | --- |
| Models | The builders in `src/client/textures` |
| `unused_ak47` | `data/weapon/ak47.csm` of the official 0.24b client. The game never loads it |
| `bill_*` textures | `texture/cash_*.png` of the official 0.24b client |
| All other textures | The generators in `src/client/textures/textures.c` |

To make the pack again, you need the Visual Studio build tools, Blender, Python with numpy and Pillow, and a folder of the game:

```bat
python -P tools\blender_pack.py --game <folder of the game> --preview
```

The tool deletes the old pack in `blender` first.
