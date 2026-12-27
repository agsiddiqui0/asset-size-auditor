# Asset Size Auditor (Unreal Engine 5 editor plugin, C++)

An editor tool that shows what each asset really costs. It scans a content folder and reports each asset's size on disk, how many other assets it depends on, and its total size once all of those are added up. It also flags oversized and possibly unused assets, and exports the results to CSV.

Built with Unreal Engine 5.9.

![Results table](Docs/results-table-2.png)

## Features
- Scan any content path (like `/Game` or `/Game/Characters`), including subfolders
- Table with name, class, size, dependency count, total size, chunk and flags, sortable by clicking the column headers
- Chunk column showing which packaged chunk (pak file) each asset is assigned to
- Flagged assets shown in red:
  - **Oversized:** larger than 50 MB on disk
  - **Possibly unused:** no other asset references it (chunk labels don't count)
- Summary line with the asset count, combined size and number of flagged assets
- CSV export to `Saved/AssetAudit.csv`, in the same order as the table

## How it works
1. **Find the assets.** The Asset Registry lists every asset under the path, so nothing has to be loaded into memory. Scanning is disabled until the registry has finished loading, since an early scan would miss assets.
2. **Walk the dependencies.** A breadth-first search starts at each asset and follows its references. A visited set makes sure each package is only counted once, and stops the search from looping forever when assets reference each other. `/Script` packages are skipped because they are code, not content.
3. **Add up the sizes.** The total size is the asset plus everything the search reached. Package sizes are saved in a cache, so a dependency shared by many assets is only looked up once per scan.

The scan logic (`AssetAuditCore`) has no UI code. The table and buttons are in a separate Slate widget (`SAssetAuditPanel`).

## Reading the results
- Sizes are for the files in the project, not the final packaged game.
- Shared dependencies count toward every asset that uses them, so total sizes shouldn't be added together.
- Assets that reference each other in a loop have the same total size. For example, a level and its separately saved actors all show the size of the whole level.
- "Possibly unused" is a hint to check, not a reason to delete. Code can still load an asset by its path.
- Chunks come from the project's Primary Asset Labels and Asset Manager rules, and assets with no rule show chunk 0. The game is only split into chunks if **Generate Chunks** is on in the project's Packaging settings.

## Building
1. Clone the repo, right-click `auditDemo.uproject` and choose **Generate Visual Studio project files** (on Windows 11 it's under **Show more options**).
2. Open the generated `.sln`, choose **Development Editor / Win64**, and build.
3. Open `auditDemo.uproject`. Sample content isn't included, so use **Content Browser -> Add -> Add Feature or Content Pack** and add **Third Person** to have assets to scan.

## Using it
1. Open **Window -> assetAuditor**.
2. Enter a content path and click **Scan**.
3. Click a column header to sort, or **Export CSV** to save the table.

## Project layout
- `Plugins/assetAuditor/` - the plugin (this is the project)
- `Source/auditDemo/` - the host project that loads the plugin
