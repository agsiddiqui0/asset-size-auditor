# Asset Size Auditor (Unreal Engine 5 editor plugin, C++)

**Status: work in progress.**

An editor tool that scans a content folder and reports each asset's disk size, its dependencies, and its total cost once everything it pulls in is added up. It flags oversized and possibly unused assets and exports the results to CSV.

## Planned features
- Scan a content path through the Asset Registry
- Breadth-first dependency walk with a visited set and a size cache
- Sortable Slate table (name, class, size, dependency count, total size) with flagged rows
- CSV export

## Project layout
- `Plugins/assetAuditor/` - the plugin (this is the project)
- `Source/auditDemo/` - the host project that loads the plugin

## Building
1. Clone the repo and right-click `auditDemo.uproject` -> **Generate Visual Studio project files**.
2. Open the generated `.sln`, choose **Development Editor / Win64**, and build.
3. Starter content is not included. In the editor, use **Content Browser -> Add -> Add Feature or Content Pack** and add **Third Person** to have assets to scan.
