# Pictures of the interface

Every file has one purpose. Colours are read from the pictures when the game starts, there are none in the code except white and black.

| File | What is in it |
|---|---|
| `colors/common.png` | text, surfaces, lines, shades |
| `colors/controls.png` | toggles, sliders, scroll bars, progress |
| `colors/chat.png` | names and lines |
| `colors/touch.png` | the stick, its opacity is in the colour |
| `icons/white.png` | one colour, the game tints them and adds the shadow of a text |
| `icons/color.png` | drawn as they are |
| `controls.png` | frames that stretch: buttons, rows, fields, panels |
| `containers.png` | armour, furnace |
| `status.png` | hearts, armour, air |
| `hotbar.png` | one slot, repeated |
| `touch.png` | keys on the screen, the opacity is in the picture |
| `logo.png` | main menu |
| `logo2.png` | the blue logo, a spare one: the game does not use it yet |

## Colours

A colour is a square of 8x8, the game takes the point in its middle. A row is a group. Paint over a square to change the colour everywhere.
The frames of buttons and panels have their tones in `controls.png`.

### `colors/common.png`

| Row | From left to right |
|---|---|
| 1. Text | **Text** (names, buttons), **Soft** (second line, icons in rows), **Dim** (values, hints in fields), **Off** (cannot be pressed), **Missing** (a recipe without its items), **Wrong** (an error), **OnGreen** (second line on a green button) |
| 2. Text over a picture | **Hint** (loading, disconnection), **Version** (corner of the main menu), **Count** (number of items, icons of the sidebar at rest), **ItemName** (name of an item over the cursor), **Splash** (the phrase at the logo) |
| 3. Surfaces | **Header**, **HeaderTop** (its light edge), **HeaderBottom** (its lower edge), **Ground** (sidebar, behind containers), **ListBottom** (under the cells of a list), **CellInside** (behind the preview of an item), **RowHover** (over a row under the mouse) |
| 4. Lines | **Line** (under the header, beside the sidebar), **Section** (after the title of a section), **GroupDark** (groove in an open group), **GroupLight** (groove in an open group), **GroupSide** (at the left of its content), **TabTop** (edges of the open category), **TabLeft**, **TabBottom** |
| 5. Over the world | **MenuShade** (behind a menu), **ListShade** (behind the settings), **QuestionShade** (behind a question), **ListShadow** (under the header, fades to nothing), **MainMenuShade** (over the panorama) |
| 6. Special screens | **DeathTop**, **DeathBottom**, **Sleep** (at its darkest), **SignTop**, **SignBottom** |

### `colors/controls.png`

| Row | From left to right |
|---|---|
| 1. Toggle, slider | **On** (handle, chosen square), **OnTrack**, **Off** (handle), **OffTrack** |
| 2. Choice | **Border** (square that is not chosen), **ChosenBorder** |
| 3. Scroll bar | **Thumb**, **Track**, **ContainerThumb** (at rest), **ContainerTrack**, **ChatThumb** |
| 4. Progress | **Done** (loading, moving items), **DoneTrack** (loading), **MoveTrack** (moving items), **Drop** (fills the slot while an item is held to be dropped), **DropSlot** (tints this slot) |
| 5. Marks | **Badge** (number on a category), **Unread** (dot on the chat button), **UnreadEdge** |
| 6. Durability | **Whole** (an item mixes these two), **Broken**, **WholeTrack** (and these two behind them), **BrokenTrack** |

### `colors/chat.png`

| Row | From left to right |
|---|---|
| 1. Names of players | **Name0**, **Name1**, **Name2**, **Name3**, **Name4**, **Name5**, **Name6**, **Name7** |
| 2. Other lines | **Server** ([server]), **Game** (joined, left, died) |
| 3. Behind the text | **InGame**, **Open** |

### `colors/touch.png`

| Row | From left to right |
|---|---|
| 1. Stick | **Plate** (outer circle), **Shade** (two circles inside), **Knob**, **KnobMiddle** (its light circle) |

## Pictures

A picture stands in the left upper corner of its cell.

A **square** can be redrawn freely, the code stays the same: `icons/white.png` but its last row, all of `icons/color.png`, the armour in `containers.png` (16x16).
The last row of `icons/white.png` stands against a text or an edge: the code knows the sizes of these.

In `status.png` a heart and its half have no outline, they stand over `HeartEmpty`, after a blow over `HeartEmptyBright` with `HeartLost` between them.

### `icons/white.png`, cells of 16x16

| Row | From left to right |
|---|---|
| 1 | Close, Reset, List, Tabs |
| 2 | Controls, Sound, Network, Players, Rules, Message |
| 3 | Key, Pause, Chat, Send, Camera |
| 4 | Next, Down, Lock, PasswordDot, Eye, EyeClosed, EyeLine |

### `icons/color.png`, cells of 20x20

| Row | From left to right |
|---|---|
| 1 | World, Graphics |
| 2 | Structures, Tools, FoodArmor |
| 3 | Decorations |

### `controls.png`, cells of 16x16

| Row | From left to right |
|---|---|
| 1 | Button, ButtonDown, Green, GreenDown, Red, RedDown |
| 2 | Row, RowChosen, Field, List, Cell, Slot |
| 3 | Panel, PanelTab, Chosen, PanelTabRight |

### `containers.png`, cells of 24x24

| Row | From left to right |
|---|---|
| 1 | Helmet, Chestplate, Leggings, Boots |
| 2 | Flames, FlamesOut |
| 3 | Arrow, ArrowEmpty |

### `status.png`, cells of 16x16

| Row | From left to right |
|---|---|
| 1 | Heart, HeartHalf, HeartEmpty |
| 2 | Armor, ArmorHalf, ArmorEmpty |
| 3 | Air, AirBurst |
| 4 | HeartEmptyBright, HeartLost, HeartLostHalf |

### `hotbar.png`, cells of 32x32

| Row | From left to right |
|---|---|
| 1 | Slot |

### `touch.png`, cells of 24x24

| Row | From left to right |
|---|---|
| 1 | Forward, Left, Right, Back, ForwardLeft, ForwardRight |
| 2 | ForwardDown, LeftDown, RightDown, BackDown, ForwardLeftDown, ForwardRightDown |
| 3 | Jump, Sneak, FlyUp, FlyDown, StopFlying |
| 4 | JumpDown, SneakDown, FlyUpDown, FlyDownDown, StopFlyingDown |
| 5 | SneakOn |

### `logo.png`

| Row | From left to right |
|---|---|
| 1 | Logo |

### `logo2.png`

| Row | From left to right |
|---|---|
| 1 | LogoBlue |
