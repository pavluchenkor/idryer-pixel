# Print settings

The part files are on the [Models for printing](cad.md) page. Print all the parts, except the grid, with standard settings.

## General settings

| Setting | Value |
|---|---|
| Material | PLA |
| Layer height | 0.2 mm |
| Walls | 2 |
| Infill | 10% |
| Color | outer frame — white; inner frame and grid — black |

!!! tip "Quantity"
    `x2` or `x4` in a part name is the quantity: print this part 2 or 4 times.

!!! note "Front glass"
    Do not print the `PC_Glass` model. It is the front glass, 542×158×2 mm: use the model to take dimensions when you cut the glass.

Choose the stands `Stand_x2` or the hooks `Hook_x2`: the stands if PIXEL will stand, the hooks if it will hang.

## Grid

The grid `Grid_x2` separates the pixels so that their light does not mix. It is a thin-walled part: the walls between the cells are 0.6 mm thick, the cell pitch is 4 mm, the height is 4 mm.

The slicer must print each wall as one line. Then the walls are even, and the print has no unnecessary passes.

1. In the slicer, set the line width equal to the wall thickness: start with 0.6 mm.
2. Slice the model and open the layer preview.
3. Make sure that each wall has one line: no second pass next to it and no infill inside.
4. If the slicer puts two lines or skips walls, change the line width and slice again.

![Layer preview of the grid: each wall is one line](../img/pixel-print-grid.gif)

This is the correct preview: the nozzle goes along each wall once.
