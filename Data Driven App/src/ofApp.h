
#pragma once
#include "ofMain.h"
#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cctype>

struct CountryProfile {
    std::string name;
    std::string officialName;
    std::string capital;
    std::string population;
    std::string currency;
    std::string region;
    std::string subregion;
    std::string languages;
    std::string area;
    std::string code;
    std::string flagUrl;
    std::string description;
    std::string callingCode;
    std::string drivingSide;
};

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void exit() override;

    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;
    void mouseScrolled(int x, int y,
        float scrollX, float scrollY) override;

    void mouseDragged(int x, int y, int button) override;
    void mouseReleased(int x, int y, int button) override;
    void urlResponse(ofHttpResponse& response);

private:
    struct CountryEntry {
        std::string name;
        std::string code;
        std::string alpha3;
        std::string region;
        std::vector<std::string> aliases;
    };

    struct ClickTarget {
        ofRectangle bounds;
        std::string action;
        std::string value;
    };

    CountryProfile country;

    std::vector<CountryEntry> directory;
    std::vector<CountryEntry> suggestions;
    std::vector<std::string> history;
    std::vector<ClickTarget> targets;

    std::vector<std::string> regions = {
        "All regions", "Europe", "Asia",
        "Africa", "Americas",
        "Oceania", "Antarctic"
    };

    std::vector<std::string> quickCountries = {
        "United Kingdom", "France",
        "Germany", "Ireland"
    };

    std::string apiKey;
    std::string searchText;
    std::string requestedCountry;
    std::string statusMessage;
    std::string directoryStatus;
    std::string activePage = "Explore";
    std::string activeRegion = "All regions";

    size_t cursor = 0;
    size_t selectionAnchor = 0;

    bool focused = true;
    bool loading = false;
    bool hasResult = false;
    bool hasError = false;
    bool flagLoaded = false;
    bool directoryReady = false;
    bool directoryLoading = false;

    int profileRequest = -1;
    int flagRequest = -1;
    int directoryRequest = -1;
    int directoryOffset = 0;
    int directoryTotal = 0;
    // directoryPage now represents the first visible row, not a page.
    int directoryPage = 0;
    int directoryMaxRow = 0;
    int directoryVisibleRows = 1;
    bool draggingDirectoryScrollbar = false;
    float scrollbarGrab = 0;
    ofRectangle directoryScrollbar;
    ofRectangle directoryThumb;
    void scrollDirectory(int rows);
    void positionDirectoryScrollbar(float y);

    float requestStarted = 0;
    float directoryStarted = 0;

    float scale = 1;
    float canvasW = 1200;
    float canvasH = 760;

    float sidebarW = 225;
    float contentX = 249;
    float contentW = 927;

    ofTrueTypeFont logoFont;
    ofTrueTypeFont titleFont;
    ofTrueTypeFont headingFont;
    ofTrueTypeFont valueFont;
    ofTrueTypeFont bodyFont;
    ofTrueTypeFont smallFont;
    ofTrueTypeFont labelFont;

    ofImage countryFlag;
    ofURLFileLoader httpLoader;
    ofRectangle searchBounds;

    void loadDirectory();
    void requestDirectoryPage();
    void searchCountry(const std::string& query);
    void resetSearch();

    void updateSuggestions();
    void processDirectory(const ofJson& root);
    void processProfile(const ofJson& root);

    void drawSidebar();
    void drawHeader();
    void drawSearch();
    void drawExplorer();
    void drawDirectory();
    void drawHistory();
    void drawSuggestions();
    void drawFooter();

    void drawCard(float x, float y, float w,
        float h, const std::string& label,
        const std::string& value,
        const ofColor& accent);

    void button(const ofRectangle& rect,
        const std::string& text,
        const ofColor& colour,
        const std::string& action,
        const std::string& value = "");

    void panel(float x, float y, float w,
        float h, const ofColor& colour,
        float radius = 12);

    void write(ofTrueTypeFont& font,
        const std::string& text, float x,
        float y, const ofColor& colour);

    void eraseSelection();
    void insertText(const std::string& text);
    void moveCursor(size_t position, bool selecting);

    std::vector<CountryEntry> filteredDirectory();

    const ofJson* getObjects(const ofJson& root);

    std::string safeString(const ofJson& object,
        const std::string& key,
        const std::string& fallback = "");

    std::string joinNames(const ofJson& items);
    std::string encodeUrl(const std::string& text);
    std::string formatNumber(long long number);

    std::string fit(const std::string& text,
        ofTrueTypeFont& font, float width);

    std::vector<std::string> wrap(
        const std::string& text,
        ofTrueTypeFont& font, float width);

    int sendRequest(const std::string& url,
        const std::string& name,
        bool authenticated = true);
};
