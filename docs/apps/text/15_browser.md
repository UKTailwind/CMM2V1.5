# The Web Browser

The web browser shows web pages from the internet on the Colour Maximite 2's own screen, with their text, pictures and layout, and you follow links with the mouse as on any other computer. It is NetSurf, a browser written for small computers, with the Colour Maximite 2's screen, keyboard, mouse and network.

It needs a Generation 2 or 3, the Wi-Fi module, OPTION WIFI set so that the Colour Maximite 2 has joined your network (MM.INFO(IP ADDRESS) shows whether it has), and firmware 8.00.00b7 or later.

## Installing It

Copy the browser folder from the programs zip to the root of the SD card, so that the card has A:/browser. It holds:

{widths: 14,38}
| File | What it is |
| browser.app | The browser |
| cacert.pem | The certificate authorities that HTTPS sites are checked against |
| res | NetSurf's own pages and style sheets, and its settings (Choices) |
| fonts | The DejaVu fonts every page is drawn in |

It must be A:/browser: the browser looks for its fonts and settings there.

## The Screen Mode

The browser draws in the mode the screen is in, and that mode must have 16-bit colour, for the pictures. Set one before you start it:

```
MODE 9,16
RUN "A:/browser/browser.app"
```

MODE 9,16 is 1024x768, MODE 11,16 is 1280x720, and on a Generation 3 MODE 18,16 is 1024x600, which suits many web pages well. In any other mode the browser stops with "The browser needs a mode of 16-bit colour".

To have such a mode all the time, so that the monitor does not change mode each time the browser starts, make it the default:

```
OPTION DEFAULT MODE 9,16
```

## Starting It

```
RUN "A:/browser/browser.app"
```

opens the browser's home page, mather.host. To go straight to another page, give its address after a comma:

```
RUN "A:/browser/browser.app", https://en.wikipedia.org/wiki/Maximite
```

Run it from any folder on drive A.

## Using It

The bar at the top has, from the left: Back, the pages you have been to, Forward, Stop, Reload, the address of the page, and on the right a symbol that turns while a page is loading and the button that closes the browser. The line at the bottom says what the browser is doing, and the address of a link when the mouse is over it.

- **Following a link:** click it. The pointer becomes a hand over a link.
- **Going to an address:** click in the address, type the new one and press Enter.
- **Scrolling:** the mouse wheel, the arrow keys, Page Up and Page Down, Home and End, or the scroll bars.
- **Forms:** click in a box to type in it, and click its button to send it. A search box works this way.
- **Going back:** the Back button.

A page loads in a few seconds; a big one, a Wikipedia article for example, can take ten or more, and its pictures arrive while you read.

## Leaving It

**Ctrl-C**, or the button at the right of the bar. MMBasic carries on with the screen cleared.

## Downloads

A link to a file that is not a web page, a zip or a PDF for example, saves the file in A:/downloads, a folder the browser makes if it is not there. The line at the bottom shows how far it has got. The card's writing speed sets the time a download takes. A download still going when you leave the browser is stopped and its part deleted.

## What It Shows

- Pages written in HTML and CSS, including most of the CSS that sites use today: CSS variables, flexible boxes and calc(), clamp(), min() and max().
- Pictures in JPEG (progressive JPEG too), PNG, GIF, BMP and SVG. A large JPEG is decoded at a smaller size, to save memory.
- Text in the DejaVu fonts, whatever fonts the page asks for. They cover the European, Greek and Cyrillic alphabets and many others, but not Chinese, Japanese or Korean, or emoji.

## What It Does Not Do

- **No JavaScript.** Pages that build themselves with JavaScript show little or nothing. Sites that are made to work without it, as Wikipedia, mather.host and many news and information sites are, work well. Text-only versions of news sites, text.npr.org and lite.cnn.com for example, are quick and easy to read.
- No video or sound, and no CSS grid layout: a grid's parts come one under another.
- Rounded corners, shadows and see-through colours are drawn square, without shadows and solid.
- One page at a time: there are no tabs or windows.

## Memory

The browser has about 20MB for the page it shows. A page that needs more is stopped, and the browser shows a page that says so; Back takes you to the page before, and the browser carries on.

## Certificates and the Clock

For an HTTPS address the browser checks that the site's certificate was signed by one of the authorities in cacert.pem, as curl does. **The clock must be right**: with the wrong date every HTTPS site is refused. WEB NTP sets the clock from the internet, and a DS3231 keeps it. cacert.pem is the same file as curl's, and can be brought up to date in the same way (see the chapter on curl).

## The Home Page and the Text Size

A:/browser/res/Choices holds the browser's settings, one to a line, and the editor can change them:

{widths: 22,30}
| Line | What it sets |
| homepage_url:https://mather.host/ | The page the browser opens with when RUN gives it no address |
| font_size:120 | The text's size in tenths of a point: 120 is 12 point |

A:/browser/res/user.css is a style sheet applied after every page's own, which changes how a site is drawn where it needs it on the Colour Maximite 2.
