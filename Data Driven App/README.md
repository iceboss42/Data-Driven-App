# ATLAS — Country Facts Explorer

CodeLab II · Data Driven Application · C++ and openFrameworks 0.12.1

Search by country name or ISO code, browse regions and view capitals, populations, currencies and flags using REST Countries.

## Build the desktop app

1. Install openFrameworks 0.12.1 for Visual Studio and Visual Studio 2022 with the desktop C++ workload on Windows.
2. Copy this folder into the SDK as `apps/myApps/CountryFactsExplorer`. Keep `src` and `bin/data` in place.
3. Set the local environment variable `REST_COUNTRIES_API_KEY` before starting Visual Studio. Keep your key out of Git.
4. Open `emptyExample.sln`, select Release and x64, then build and run the C++ project. Internet access is required.

## Distribution

The original README.txt also describes a separately packaged Windows executable. The launcher source is included here, but the packaged executable and runtime DLLs are distributed separately. Font licences are in `bin/data/fonts`.

See the source comments and development document for acknowledgements.
