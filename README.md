# Asset Size Auditor (Unreal Engine 5 editor plugin, C++)

This is an editor tool that shows the full size cost of each asset in a content folder. It reports each asset's size on disk, how many other assets it depends on (directly or indirectly), and its total size (which is the asset plus all of those dependencies). Additionally, this tool flags oversized and possibly unused assets, with the option to export the results to CSV.

Built with Unreal Engine 5.9.

![Results table](Docs/results-table-3.png)

*The oversized limit was lowered from 50 MiB to 1 MiB for this screenshot to show all three flag colors.*

## Features
- Scan any content path (like `/Game` or `/Game/Characters`), including subfolders
- Right-click a folder in the Content Browser and choose **Audit folder** to scan it directly
- Table with name, class, size, dependency count, total size, chunk and flags. Click a column header to sort (every column except flags)
- Chunk column showing which packaged chunk (pak file) each asset is assigned to
- Flagged assets are colored by priority: red for rows with both flags, orange for oversized-only rows, yellow for possibly-unused-only rows
  - **Oversized:** the asset's own file is larger than 50 MiB (its dependencies don't count toward this)
  - **Possibly unused:** no other asset references it (chunk labels don't count)
- Summary line with the number of assets, the sum of their own sizes, and how many are oversized or possibly unused
- CSV export to `Saved/AssetAudit.csv`, in the same order as the table
- **Hard references only** checkbox to leave soft and editor-only references out of the dependency count and total size

## How it works
1. **Find the assets.** The Asset Registry lists every asset under the path, meaning the assets themselves don't have to be loaded into memory. Scanning is disabled until the registry has finished loading, since an early scan would miss assets.
2. **Walk the dependencies.** A breadth-first search starts at each asset, finds everything it references, then everything those reference, and so on. This includes engine and plugin content outside the scanned folder. A visited set makes sure each package is only counted once, and stops the search from looping forever when assets reference each other. `/Script` packages are skipped because they are code, not content.
3. **Add up the sizes.** The total size is the asset plus everything the search reached. Package sizes are saved in a cache, which means a dependency shared by many assets is only looked up once per scan.

The scan logic (`AssetAuditCore`) has no UI code. The table and buttons are in a separate Slate widget (`SAssetAuditPanel`).

## Reading the results
- Sizes are for the asset files saved on disk. Unreal converts and compresses assets when packaging, so sizes in the final game will be different.
- By default, dependencies include soft references (assets loaded only when needed) and editor-only references. Consequently, a total can be larger than what loads with the asset. Tick **Hard references only** to leave those out.
- Shared dependencies count toward every asset that uses them. As a result, adding up the Total Size column would count them more than once.
- Assets that reference each other in a loop have the same total size. For example, a level and its separately saved actors all show the size of the whole level and everything it uses.
- "Possibly unused" is a hint to check, not a reason to delete. Code can still load an asset by its path.
- Chunks come from the project's Primary Asset Labels and Asset Manager rules, and assets with no rule show chunk 0. The game is only split into chunks if **Generate Chunks** is on in the project's Packaging settings.

## Building
1. Clone the repo, right-click `auditDemo.uproject` and choose **Generate Visual Studio project files** (on Windows 11 it's under **Show more options**).
2. Open the generated `auditDemo.sln`, choose **Development Editor / Win64**, and build.
3. Open `auditDemo.uproject`. Sample content isn't included, so use **Content Browser -> Add -> Add Feature or Content Pack** and add **Third Person** to have assets to scan.

## Using it
1. Open **Window -> assetAuditor**, enter a content path and click **Scan**. Or right-click a folder in the Content Browser and choose **Audit folder**.
2. Click a column header to sort, or **Export CSV** to save the table.

## Project layout
- `Plugins/assetAuditor/` - the plugin (this is the project)
- `Source/auditDemo/` - the host project that loads the plugin
