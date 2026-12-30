# Feed and screens

## Terms

| Term | Meaning |
|---|---|
| Feed | the list of what the panel shows, in a loop |
| Set | a saved feed; the panel shows one set at a time |
| Feed item | a device, your own screen, a data source, a printer or an animation |
| Screen | one picture on the panel; an item can have several |
| Cell | a part of the screen with one value, text, indicator, animation or icon |

## Feed

Until you put together a feed, the panel shows in turn your own screens, the devices in your account that are online now, and the printers.

1. Press **+** (**Add to the feed**).
2. Choose a tab: **Sources**, **Devices**, **Animations**, **My screens** or **Gallery**.
3. Press what you need. It goes to the end of the feed.
4. Drag the items into the order you want.
5. Press **Save**. Some items, such as a screen from the gallery, are saved at once.

The panel switches to the new feed on the next loop.

On the portal:

![The panel's feed on the portal](../img/pixel-ui-feed.png)

In the app:

![The panel's feed in the app](../img/pixel-app-feed.png){ width="320" }

On the portal:

![Add to feed window](../img/pixel-ui-add.png)

In the app:

![Add to the feed window in the app](../img/pixel-app-add.png){ width="320" }

- To hide an item for a while, turn off **Show on the panel** on its card.
- To remove an item, press **Remove from the feed** (the bin icon on the portal).
- A feed holds up to 24 items.
- A screen from the gallery is added as your own copy.
- A device or printer with an error is shown first, even if it is hidden or not in the feed.

### Sets

Sets let you change what the panel shows quickly. For example, one for work and another for streaming.

1. Press **New set**.
2. Add items.
3. Press **Save**.

You can have up to 8 sets.

To make the panel show another set, select it and press **Show on the panel**. The set shown on the panel cannot be empty.

## Device screens

Every device in the iDryer project, such as a dryer, a storage unit or a chamber heater, has a set of built-in screens. The panel shows them in turn. Printers you add as sources have built-in screens too: the panel picks the one that fits the printer's state.

!!! info "You can build your own screens too"
    You are not limited to the built-in screens. Change a ready-made screen or build [your own](#own): it can show your devices and any [data sources](sources.md), such as printers, YouTube, Discord, numbers from websites and from your scripts.

To open a device's screens, press the item in the feed. In the app, then tap **Edit screens**.

![Dryer main screen](../img/pixel-screen-dryer-main.png)

![Temperature chart](../img/pixel-screen-dryer-temp-chart.png)

![Storage screen](../img/pixel-screen-storage-norm.png)

![Chamber heater screen](../img/pixel-screen-heater-main.png)

- Screens are shown in the order of the list.
- No more than 5 screens of one item are shown.
- A device's set of screens is shared by all your panels.
- Until you change anything, the panel shows the built-in screens. After the first change, the set becomes yours.
- To get the built-in screens back, press **Reset to default screens** (**Reset to default** in the app).

To add a screen, press **Add a screen** and choose a ready-made one or **Empty screen**.

On the portal:

![Device screens](../img/pixel-ui-screens.png)

In the app:

![Device screens in the app](../img/pixel-app-screens.png){ width="320" }

<a id="own"></a>

## Your own screen

Your own screen is not tied to one device. It can show up to 8 devices and sources together. For example:

![Own screen: four printers](../img/pixel-screen-own-printers.png)

![Own screen: rates and weather](../img/pixel-screen-own-markets.png)

1. Press **+** in the feed.
2. On the **My screens** tab, press **Own screen**.
3. Enter a name and press **Create and set up**.
4. Build the screen from cells. For each cell, choose **From**: a device or a source.
5. Save.

When you edit your own screen, the change shows in every set that uses it.

## Screen editor

A screen is a grid of 4 columns and 2–4 rows.

1. Choose **Grid rows**: 2, 3 or 4.
2. Select free squares: with the mouse on the portal, with a finger in the app.
3. In the **Element** field, choose **Value**, **Indicator** or **Animation**. For your own text, use a value: **Value from** → **Text**. The icon and the plate are set in the cell itself.
4. Choose what to show. Set the font, alignment and colours.
5. Press **Save**.

Panels that are online get the screen at once.

- To move a cell, drag it.
- To resize it, pull the white corner.
- A screen holds up to 12 cells.
- The preview can show **Sample** (made-up values) or **Live** (what the device has now).

!!! warning "Latin letters only"
    The panel's fonts have no Cyrillic. Write texts and names in Latin letters.

On the portal:

![Editor: a selected cell and its settings](../img/pixel-ui-editor.png)

In the app:

![Editor in the app: a selected cell and its settings](../img/pixel-app-editor.png){ width="320" }

### Screen settings

| Setting | What it sets |
|---|---|
| **Background** | no background, colours, a system background or an animation |
| **Effect** | a shine or a ring on top of the screen |
| **Display condition** | when the screen appears, for example only while the device is running |
| **Sound when the screen appears** | **No sound**, **Info**, **Warning** or **Error** |

If the condition is not met, the screen is skipped. If none of an item's screens fit, the whole item is skipped.

## Animations

1. Open **Animations** and press **Upload GIF**.
2. Choose a GIF file of up to 8 MB.
3. If the size is not 128×32, choose how to fit it: **Fill** crops the edges, **Fit** leaves margins, **As is** keeps the size, which is handy for a small animation in a cell.
4. Check the preview and save.

After fitting, the animation must take no more than 200 KB. You can keep up to 32 animations.

An animation can be a background, go into a cell or straight into the feed. One screen holds one uploaded animation. System backgrounds do not count.

## Icons

Take an icon from the catalogue or draw one dot by dot. The catalogue search is in English. If you change a ready-made icon, it is saved among yours.

## Gallery

The gallery holds screens, animations and icons shared by other people. Open **Screens**, **Animations** or **Icons**.

Press **Copy to mine** on the portal or **Take a copy** in the app. You get your own copy, and the original stays with its author.

!!! warning "New screens and icons are visible to everyone"
    A screen or icon you create goes straight into the public gallery. Do not put personal data on it. To take your work out of the gallery, open it and press **Make private**.

Copies from the gallery stay private until you publish them yourself. An unchanged copy cannot be published. An animation gets into the gallery only if **Public** is ticked when you upload it.

!!! warning "Publish only what you have the rights to"
    Other people's logos and works are removed from the gallery on complaint.

You cannot delete an animation or icon that is used on a screen. Remove it from the screen first.
