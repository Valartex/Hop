# README media

The English and Russian READMEs share five looping animated WebP demonstrations
with the English application interface:

- `hero-demo-en.webp`: search for a location, select it, click Connect, show
  Connecting and Connected, click Disconnect, and return to the disconnected
  state. A local UI fixture models the connection transitions without starting
  a service or tunnel. This is an interface demonstration, not a recording of
  a real VPN connection.
  The Connected state shows illustrative response time plus download/upload
  rates for VPN and direct traffic; these values update during the demonstration.
- `connections-demo-en.webp`: type a location search, select the result, clear
  the filter, and collapse/expand subscription groups.
- `pool-demo-en.webp`: choose automatic mode, select a reserve location, and
  change its position with the actual priority controls.
- `routes-demo-en.webp`: add a Direct domain exception, change its priority,
  apply the new rule order, and remove the demonstration rule.
- `history-demo-en.webp`: move across the latency chart to inspect individual
  measurements and a failed check.

The captures use the application's real QML components, English translation,
location catalog/search model, and routing controller. Input events drive the
controls; the selected location, connection UI states, pool order, and routing changes are checked
before encoding. The source frames are captured at 15 frames per second and
encoded as 1100 × 700 WebP loops with pauses for reading. A cursor, click feedback,
rounded window border, and teal/orange background frame the recordings.

All server entries are documentation fixtures. Settings are kept in memory,
no VPN session is started, and chart samples are synthetic. These demonstrations
show interface behavior, not provider availability or network benchmarks. No
subscription URLs, access keys, or real VPN profiles are included.

The still images `connections-en.png` and `latency-history-en.png` remain linked
as static alternatives. Original Russian captures are archived as `connections.png`
and `latency-history.png`.

`hop.png` is the existing orange rabbit application icon, copied from
`shared/client/images/hop/logo-preview.png` without changes. The three SVG badges
are local static assets, independent of an external badge service.

Capture helpers, source frames, contact sheets, and encoder scripts remain local.
