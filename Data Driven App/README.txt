ATLAS - COUNTRY FACTS EXPLORER

Developer: Adam Taha
Module: CodeLab II - Data Driven Application

RUNNING THE APPLICATION

1. Double-click ATLAS.exe.
2. Enter your REST Countries API key if requested.
3. Click Launch ATLAS.
4. Internet access is required for live country data.

API provider:
https://restcountries.com/

The launcher does not permanently store the API key.

SYSTEM REQUIREMENTS

Windows 10 or Windows 11, 64-bit.
.NET Framework 4.5 or later.
Compatible OpenGL graphics driver.
Internet connection.

SOURCE CODE

The original application uses C++ and openFrameworks 0.12.1.

To rebuild:
1. Obtain openFrameworks 0.12.1 for Visual Studio.
2. Create a CountryFactsExplorer project folder
   inside apps/myApps.
3. Copy the supplied source and project files there.
4. Place the supplied data folder inside bin.
5. Compile using Visual Studio 2022 with C++ tools.

The source package requires the openFrameworks SDK.

The standalone launcher embeds the compiled application,
fonts and Microsoft runtime DLLs. It extracts them
automatically to a temporary directory when launched.

Font licences are included in the data/fonts folder.

Development assistance is documented in the accompanying development report.

