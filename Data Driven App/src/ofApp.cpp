
#include "ofApp.h"

// ============================================================
// ATLAS - COUNTRY FACTS EXPLORER
// Developer: Adam Taha
// Module: CodeLab II - Data Driven Application
//
// AI assistance: OpenAI ChatGPT
// https://chatgpt.com/
//
// AI-assisted implementation includes responsive GUI design,
// REST Countries integration, pagination, search suggestions,
// keyboard shortcuts, error handling and debugging.
//
// References:
// https://restcountries.com/docs/countries
// https://openframeworks.cc/documentation/
// ============================================================

namespace {
    const ofColor BG(9, 15, 28);
    const ofColor SIDE(15, 25, 43);
    const ofColor PANEL(20, 33, 53);
    const ofColor PANEL2(27, 43, 65);
    const ofColor BORDER(42, 58, 80);

    const ofColor WHITE(241, 245, 249);
    const ofColor MUTED(148, 163, 184);

    const ofColor TEAL(45, 212, 191);
    const ofColor BLUE(96, 165, 250);
    const ofColor GOLD(251, 191, 36);
    const ofColor PURPLE(167, 139, 250);
    const ofColor PINK(251, 113, 133);

    const ofColor GREEN(52, 211, 153);
    const ofColor RED(248, 113, 113);

    const std::string API =
        "https://api.restcountries.com/countries/v5";
}

// ============================================================
// INITIALISATION
// ============================================================

void ofApp::setup() {
    ofSetWindowTitle(
        "ATLAS | Country Facts Explorer | Adam Taha"
    );

    ofSetFrameRate(60);
    ofSetVerticalSync(true);
    ofEnableAlphaBlending();

    logoFont.load(
        "fonts/Poppins-Bold.ttf", 25, true, true
    );

    titleFont.load(
        "fonts/Poppins-Bold.ttf", 28, true, true
    );

    headingFont.load(
        "fonts/Poppins-SemiBold.ttf",
        19, true, true
    );

    valueFont.load(
        "fonts/Inter-Bold.ttf", 19, true, true
    );

    bodyFont.load(
        "fonts/Inter-Regular.ttf",
        13, true, true
    );

    smallFont.load(
        "fonts/Inter-Regular.ttf",
        10, true, true
    );

    labelFont.load(
        "fonts/Inter-SemiBold.ttf",
        10, true, true
    );

    char* key = nullptr;
    size_t keyLength = 0;

    if (_dupenv_s(
        &key,
        &keyLength,
        "REST_COUNTRIES_API_KEY"
    ) == 0 && key != nullptr) {
        apiKey = key;
        std::free(key);
    }

    ofRegisterURLNotification(this);

    statusMessage =
        "Discover countries around the world.";

    directoryStatus =
        "Preparing country directory...";

    if (apiKey.empty()) {
        hasError = true;
        statusMessage =
            "Configure REST_COUNTRIES_API_KEY.";
        directoryStatus =
            "API key is missing.";
    }
    else {
        loadDirectory();
    }
}

// ============================================================
// RESPONSIVE WINDOW AND REQUEST TIMEOUTS
// ============================================================

void ofApp::update() {
    scale = std::min(
        ofGetWidth() / 1200.0f,
        ofGetHeight() / 760.0f
    );

    scale = std::max(scale, 0.1f);

    canvasW = ofGetWidth() / scale;
    canvasH = ofGetHeight() / scale;

    sidebarW = 225;
    contentX = sidebarW + 25;
    contentW = canvasW - contentX - 25;

    if (loading &&
        ofGetElapsedTimef() - requestStarted > 30) {

        if (profileRequest >= 0) {
            httpLoader.remove(profileRequest);
        }

        profileRequest = -1;
        loading = false;
        hasError = true;
        hasResult = false;
        statusMessage =
            "Request timed out. Please try again.";
    }

    if (directoryLoading &&
        ofGetElapsedTimef() - directoryStarted > 30) {

        if (directoryRequest >= 0) {
            httpLoader.remove(directoryRequest);
        }

        directoryRequest = -1;
        directoryLoading = false;
        directoryStatus =
            "Directory timed out. Select Reload.";
    }
}

void ofApp::exit() {
    ofUnregisterURLNotification(this);

    if (profileRequest >= 0)
        httpLoader.remove(profileRequest);

    if (flagRequest >= 0)
        httpLoader.remove(flagRequest);

    if (directoryRequest >= 0)
        httpLoader.remove(directoryRequest);
}

// ============================================================
// MAIN DRAWING SYSTEM
// ============================================================

void ofApp::draw() {
    ofBackground(BG);

    targets.clear();

    ofPushMatrix();
    ofScale(scale, scale);

    drawSidebar();
    drawHeader();
    drawSearch();

    if (activePage == "Explore")
        drawExplorer();

    else if (activePage == "Directory")
        drawDirectory();

    else if (activePage == "History")
        drawHistory();

    drawFooter();

    // Draw suggestions last so they appear above other panels.
    drawSuggestions();

    ofPopMatrix();
}

void ofApp::panel(
    float x, float y, float w,
    float h, const ofColor& colour,
    float radius
) {
    ofSetColor(colour);
    ofFill();
    ofDrawRectRounded(x, y, w, h, radius);
}

void ofApp::write(
    ofTrueTypeFont& font,
    const std::string& text,
    float x, float y,
    const ofColor& colour
) {
    ofSetColor(colour);
    font.drawString(text, x, y);
}

void ofApp::button(
    const ofRectangle& rect,
    const std::string& text,
    const ofColor& colour,
    const std::string& action,
    const std::string& value
) {
    bool hover = rect.inside(
        ofGetMouseX() / scale,
        ofGetMouseY() / scale
    );

    ofColor c = colour;

    if (hover)
        c = c.getLerped(ofColor::white, 0.12f);

    panel(
        rect.x, rect.y,
        rect.width, rect.height,
        c, 8
    );

    std::string shown =
        fit(text, bodyFont, rect.width - 12);

    write(
        bodyFont, shown,

        rect.x +
        (rect.width -
        bodyFont.stringWidth(shown)) / 2,

        rect.y + rect.height / 2 + 5,

        WHITE
    );

    targets.push_back({rect, action, value});
}

// ============================================================
// SIDEBAR NAVIGATION
// ============================================================

void ofApp::drawSidebar() {
    ofSetColor(SIDE);
    ofDrawRectangle(0, 0, sidebarW, canvasH);

    ofSetColor(BORDER);
    ofDrawLine(
        sidebarW, 0,
        sidebarW, canvasH
    );

    // Globe-inspired logo.
    ofSetColor(TEAL);
    ofDrawCircle(36, 40, 19);

    ofNoFill();
    ofSetColor(SIDE);
    ofSetLineWidth(2);

    ofDrawEllipse(36, 40, 17, 37);
    ofDrawLine(18, 40, 54, 40);
    ofDrawLine(22, 30, 50, 30);
    ofDrawLine(22, 50, 50, 50);

    ofFill();

    write(
        logoFont, "ATLAS.",
        65, 45, WHITE
    );

    write(
        labelFont, "COUNTRY EXPLORER",
        19, 77, MUTED
    );

    write(
        labelFont, "WORKSPACE",
        19, 119, MUTED
    );

    std::vector<std::string> pages = {
        "Explore", "Directory", "History"
    };

    std::vector<std::string> labels = {
        "Explore countries",
        "Country directory",
        "Search history"
    };

    for (size_t i = 0; i < pages.size(); ++i) {
        ofRectangle bounds(
            13, 134 + i * 46,
            sidebarW - 26, 38
        );

        ofColor colour =
            activePage == pages[i]
            ? ofColor(17, 83, 86)
            : SIDE;

        button(
            bounds, labels[i],
            colour, "page", pages[i]
        );

        if (activePage == pages[i]) {
            panel(
                13, bounds.y + 8,
                3, 22, TEAL, 2
            );
        }
    }

    ofSetColor(BORDER);
    ofDrawLine(19, 281, 206, 281);

    write(
        labelFont, "EXPLORE BY REGION",
        19, 309, MUTED
    );

    for (
        size_t i = 0;
        i < regions.size();
        ++i
    ) {
        float y = 321 + i * 31;

        bool active =
            activeRegion == regions[i] &&
            activePage == "Directory";

        ofRectangle r(
            13, y,
            sidebarW - 26, 27
        );

        if (active)
            panel(
                r.x, r.y, r.width,
                r.height, PANEL2, 6
            );

        ofSetColor(active ? TEAL : MUTED);
        ofDrawCircle(29, y + 13, 3);

        write(
            bodyFont, regions[i],
            43, y + 18,
            active ? TEAL : WHITE
        );

        targets.push_back({
            r, "region", regions[i]
        });
    }

    float boxY = canvasH - 150;

    panel(
        15, boxY, sidebarW - 30,
        90, PANEL2, 10
    );

    std::string count =
        std::to_string(directory.size()) + (directoryLoading ? "..." : "");

    write(
        valueFont, count,
        29, boxY + 30, TEAL
    );

    write(
        smallFont,
        "Countries and territories",
        29, boxY + 51, WHITE
    );

    write(
        smallFont,
        directoryReady ? "Directory synchronised" :
        directoryLoading ? "Synchronising records..." : "Records loaded from API",
        29, boxY + 72, MUTED
    );

    write(
        smallFont,
        "Developed by Adam Taha",
        19, canvasH - 30, MUTED
    );
}

// ============================================================
// TOP HEADER
// ============================================================

void ofApp::drawHeader() {
    write(
        labelFont,
        "ATLAS / " + ofToUpper(activePage),
        contentX, 29, MUTED
    );

    std::string title =
        "The world, at your fingertips.";

    if (activePage == "Directory")
        title = "Discover every destination.";

    if (activePage == "History")
        title = "Your exploration journey.";

    write(
        titleFont,
        fit(title, titleFont, contentW),
        contentX, 69, WHITE
    );

    float x = contentX + contentW - 142;

    panel(
        x, 14, 142, 26,
        ofColor(16, 63, 59), 13
    );

    ofSetColor(apiKey.empty() ? RED : GREEN);
    ofDrawCircle(x + 13, 27, 4);

    write(
        smallFont,
        apiKey.empty()
        ? "KEY REQUIRED"
        : "REST COUNTRIES",
        x + 24, 31, TEAL
    );
}

// ============================================================
// SEARCH FIELD AND SELECTION
// ============================================================

void ofApp::drawSearch() {
    searchBounds.set(
        contentX,
        91,
        contentW - 190,
        46
    );

    panel(
        searchBounds.x,
        searchBounds.y,
        searchBounds.width,
        searchBounds.height,
        PANEL, 9
    );

    ofNoFill();

    ofSetColor(
        focused ? TEAL : BORDER
    );

    ofSetLineWidth(1.3f);
    ofDrawRectRounded(searchBounds, 9);

    ofFill();

    ofNoFill();
    ofSetColor(MUTED);

    ofDrawCircle(
        contentX + 20, 112, 7
    );

    ofDrawLine(
        contentX + 25, 117,
        contentX + 31, 123
    );

    ofFill();

    float textX = contentX + 42;
    float available =
        searchBounds.width - 60;

    size_t start = 0;

    while (
        start < cursor &&
        bodyFont.stringWidth(
            searchText.substr(
                start, cursor - start
            )
        ) > available - 12
    ) {
        ++start;
    }

    size_t end = searchText.size();

    while (
        end > start &&
        bodyFont.stringWidth(
            searchText.substr(start, end - start)
        ) > available
    ) {
        --end;
    }

    std::string visibleText =
        searchText.substr(start, end - start);

    if (searchText.empty()) {
        write(
            bodyFont,
            "Search a country or ISO code",
            textX, 120, MUTED
        );
    }
    else {
        size_t left = std::max(
            start,
            std::min(cursor, selectionAnchor)
        );

        size_t right = std::min(
            end,
            std::max(cursor, selectionAnchor)
        );

        if (focused && right > left) {
            float selectionX =
                textX +
                bodyFont.stringWidth(
                    searchText.substr(
                        start, left - start
                    )
                );

            float selectionWidth =
                bodyFont.stringWidth(
                    searchText.substr(
                        left, right - left
                    )
                );

            panel(
                selectionX, 102,
                selectionWidth, 25,
                ofColor(18, 104, 130), 2
            );
        }

        write(
            bodyFont,
            visibleText,
            textX, 120, WHITE
        );
    }

    if (
        focused &&
        static_cast<int>(
            ofGetElapsedTimef() * 2
        ) % 2 == 0
    ) {
        size_t position = std::min(
            cursor, end
        );

        float cx =
            textX +
            bodyFont.stringWidth(
                searchText.substr(
                    start, position - start
                )
            );

        ofSetColor(TEAL);
        ofDrawLine(cx, 102, cx, 126);
    }

    button(
        ofRectangle(
            contentX + contentW - 179,
            91, 108, 46
        ),
        loading ? "Loading..." : "Search",
        ofColor(13, 125, 117),
        "search"
    );

    button(
        ofRectangle(
            contentX + contentW - 61,
            91, 61, 46
        ),
        "Reset",
        PANEL2,
        "reset"
    );

    float width = (contentW - 30) / 4;

    for (
        size_t i = 0;
        i < quickCountries.size();
        ++i
    ) {
        button(
            ofRectangle(
                contentX + i * (width + 10),
                150, width, 30
            ),
            quickCountries[i],
            PANEL2,
            "country",
            quickCountries[i]
        );
    }
}

// ============================================================
// COLOUR-CODED DATA CARDS
// ============================================================

void ofApp::drawCard(
    float x, float y, float w,
    float h,
    const std::string& label,
    const std::string& value,
    const ofColor& accent
) {
    panel(x, y, w, h, PANEL, 11);

    panel(
        x + 15, y + 14,
        27, 4, accent, 2
    );

    write(
        labelFont,
        label,
        x + 15, y + 39, accent
    );

    if (
        valueFont.stringWidth(value)
        <= w - 30
    ) {
        write(
            valueFont,
            value,
            x + 15, y + 72,
            WHITE
        );
    }
    else {
        auto lines =
            wrap(value, bodyFont, w - 30);

        for (
            size_t i = 0;
            i < lines.size() && i < 2;
            ++i
        ) {
            std::string line = lines[i];

            if (i == 1 && lines.size() > 2)
                line = fit(
                    line + "...",
                    bodyFont, w - 30
                );

            write(
                bodyFont, line,
                x + 15,
                y + 63 + i * 20,
                WHITE
            );
        }
    }
}

// ============================================================
// MAIN COUNTRY EXPLORER
// ============================================================

void ofApp::drawExplorer() {
    float x = contentX;
    float w = contentW;
    float y = 201;

    if (loading || !hasResult) {
        float h = canvasH - y - 62;

        panel(x, y, w, h, PANEL, 15);

        float cx = x + w / 2;
        float cy = y + h * 0.38f;

        // Decorative orbital rings.
        ofNoFill();

        for (int i = 0; i < 4; ++i) {
            ofSetColor(
                TEAL.r, TEAL.g, TEAL.b,
                35 - i * 6
            );

            ofDrawCircle(
                cx, cy, 55 + i * 20
            );
        }

        ofFill();

        if (loading) {
            for (int i = 0; i < 12; ++i) {
                float angle = i * TWO_PI / 12;

                float a =
                    75 + 180 *
                    (sin(
                        ofGetElapsedTimef() * 8 - i
                    ) + 1) / 2;

                ofSetColor(
                    TEAL.r, TEAL.g, TEAL.b,
                    static_cast<int>(a)
                );

                ofDrawCircle(
                    cx + cos(angle) * 40,
                    cy + sin(angle) * 40,
                    5
                );
            }
        }
        else {
            ofSetColor(
                hasError ? RED : TEAL
            );

            ofNoFill();
            ofSetLineWidth(2.5);

            ofDrawCircle(cx, cy, 46);
            ofDrawEllipse(cx, cy, 40, 92);

            ofDrawLine(
                cx - 46, cy,
                cx + 46, cy
            );

            ofDrawLine(
                cx - 37, cy - 24,
                cx + 37, cy - 24
            );

            ofDrawLine(
                cx - 37, cy + 24,
                cx + 37, cy + 24
            );

            ofFill();
        }

        std::string title =
            loading
            ? "Retrieving country information"
            : hasError
              ? "Search could not be completed"
              : "Start exploring our world";

        write(
            headingFont,
            title,
            cx - headingFont.stringWidth(title) / 2,
            cy + 90,
            WHITE
        );

        std::string message =
            loading
            ? "Connecting to REST Countries..."
            : statusMessage;

        message = fit(
            message, bodyFont, w - 60
        );

        write(
            bodyFont,
            message,
            cx - bodyFont.stringWidth(message) / 2,
            cy + 120,
            hasError ? RED : MUTED
        );

        if (!loading) {
            button(
                ofRectangle(
                    cx - 110,
                    cy + 150,
                    220, 38
                ),
                "Browse country directory",
                ofColor(13, 125, 117),
                "page",
                "Directory"
            );
        }

        return;
    }

    // Country profile banner.
    panel(x, y, w, 168, PANEL, 14);

    panel(
        x, y, 5, 168,
        TEAL, 2
    );

    // Decorative rings on the right.
    ofNoFill();

    for (int i = 0; i < 3; ++i) {
        ofSetColor(45, 212, 191, 17);

        ofDrawCircle(
            x + w - 100,
            y + 82,
            35 + i * 22
        );
    }

    ofFill();

    float flagW = 208;
    float flagH = 116;

    panel(
        x + 18, y + 26,
        flagW, flagH,
        PANEL2, 9
    );

    if (
        flagLoaded &&
        countryFlag.getWidth() > 0 &&
        countryFlag.getHeight() > 0
    ) {
        float s = std::min(
            (flagW - 16) /
                countryFlag.getWidth(),
            (flagH - 16) /
                countryFlag.getHeight()
        );

        float fw =
            countryFlag.getWidth() * s;

        float fh =
            countryFlag.getHeight() * s;

        ofSetColor(255);

        countryFlag.draw(
            x + 18 + (flagW - fw) / 2,
            y + 26 + (flagH - fh) / 2,
            fw, fh
        );
    }
    else {
        write(
            smallFont,
            flagRequest >= 0
            ? "Loading flag..."
            : "Flag unavailable",
            x + 64, y + 88, MUTED
        );
    }

    float tx = x + 246;
    float tw = w - 270;

    write(
        labelFont,
        ofToUpper(country.region),
        tx, y + 28, TEAL
    );

    write(
        titleFont,
        fit(country.name, titleFont, tw),
        tx, y + 65, WHITE
    );

    write(
        bodyFont,
        fit(
            country.officialName,
            bodyFont, tw
        ),
        tx, y + 92, MUTED
    );

    auto descriptions =
        wrap(
            country.description,
            smallFont, tw
        );

    for (
        size_t i = 0;
        i < descriptions.size() && i < 2;
        ++i
    ) {
        write(
            smallFont,
            descriptions[i],
            tx, y + 115 + i * 15,
            MUTED
        );
    }

    write(
        labelFont,
        country.code,
        tx, y + 154, TEAL
    );

    write(
        headingFont,
        "Country at a glance",
        x, 400, WHITE
    );

    float gap = 12;
    float cw = (w - gap * 3) / 4;

    float cardH = std::min(
        103.0f,
        (canvasH - 480) / 2
    );

    cardH = std::max(cardH, 90.0f);

    struct Fact {
        std::string label;
        std::string value;
        ofColor colour;
    };

    std::vector<Fact> facts = {
        {"CAPITAL CITY", country.capital, TEAL},
        {"POPULATION", country.population, BLUE},
        {"CURRENCY", country.currency, GOLD},
        {"TOTAL AREA", country.area, BLUE},
        {"REGION", country.region, PURPLE},
        {"SUBREGION", country.subregion, PINK},
        {"LANGUAGES", country.languages, TEAL},
        {"CALLING CODE", country.callingCode, GOLD}
    };

    for (size_t i = 0; i < facts.size(); ++i) {
        drawCard(
            x + (i % 4) * (cw + gap),
            418 + (i / 4) * (cardH + gap),
            cw, cardH,

            facts[i].label,
            facts[i].value,
            facts[i].colour
        );
    }

    float extraY =
        418 + 2 * (cardH + gap);

    panel(
        x, extraY, w,
        39, PANEL2, 8
    );

    write(
        smallFont,
        "Driving side: " + country.drivingSide,
        x + 14, extraY + 24, MUTED
    );

    write(
        smallFont,
        "ISO country codes: " + country.code,
        x + w / 2, extraY + 24, MUTED
    );
}

// ============================================================
// COUNTRY DIRECTORY
// ============================================================

std::vector<ofApp::CountryEntry>
ofApp::filteredDirectory() {
    std::vector<CountryEntry> result;

    std::string q = ofToLower(searchText);

    for (const auto& entry : directory) {
        if (
            activeRegion != "All regions" &&
            entry.region != activeRegion
        )
            continue;

        bool matches =
            q.empty() ||
            ofToLower(entry.name).find(q)
                != std::string::npos ||
            ofToLower(entry.code).find(q)
                != std::string::npos ||
            ofToLower(entry.alpha3).find(q)
                != std::string::npos;

        for (const auto& alias : entry.aliases) {
            if (ofToLower(alias).find(q)
                != std::string::npos)
                matches = true;
        }

        if (matches)
            result.push_back(entry);
    }

    return result;
}

void ofApp::drawDirectory() {
    const float x = contentX;
    const float w = contentW;
    const float top = 260;
    const float rowH = 46;
    const float bottom = canvasH - 92;
    auto filtered = filteredDirectory();
    int count = static_cast<int>(filtered.size());
    int totalRows = (count + 1) / 2;
    directoryVisibleRows = std::max(1, static_cast<int>((bottom - top) / rowH));
    directoryMaxRow = std::max(0, totalRows - directoryVisibleRows);
    directoryPage = std::max(0, std::min(directoryPage, directoryMaxRow));

    write(headingFont, activeRegion == "All regions" ? "Country directory" : activeRegion,
          x, 218, WHITE);
    write(smallFont, std::to_string(count) + " matching countries and territories",
          x, 243, MUTED);
    button(ofRectangle(x + w - 96, 199, 96, 33),
           directoryLoading ? "Loading..." : "Reload", PANEL2, "reload");

    const float gap = 12;
    const float listW = w - 24;
    const float cw = (listW - gap) / 2;
    const int first = directoryPage * 2;
    const int last = std::min(count, first + directoryVisibleRows * 2);
    for (int index = first; index < last; ++index) {
        int i = index - first;
        const auto& item = filtered[index];
        float cx = x + (i % 2) * (cw + gap);
        float cy = top + (i / 2) * rowH;
        ofRectangle r(cx, cy, cw, 39);
        bool hover = r.inside(ofGetMouseX() / scale, ofGetMouseY() / scale);
        panel(cx, cy, cw, 39, hover ? PANEL2 : PANEL, 8);
        ofColor accent = TEAL;
        if (item.region == "Asia") accent = GOLD;
        else if (item.region == "Africa") accent = PINK;
        else if (item.region == "Americas") accent = BLUE;
        else if (item.region == "Oceania") accent = PURPLE;
        panel(cx + 7, cy + 6, 39, 27, PANEL2, 5);
        write(labelFont, item.code, cx + 16, cy + 23, accent);
        write(bodyFont, fit(item.name, bodyFont, cw - 150), cx + 56, cy + 24, WHITE);
        write(smallFont, item.region, cx + cw - 83, cy + 24, accent);
        targets.push_back({r, "country", item.name});
    }
    if (count == 0) {
        write(bodyFont, directoryLoading ? "Retrieving country records..." : "No matching countries.",
              x + 20, 300, MUTED);
    }
    directoryScrollbar.set(x + w - 12, top, 12, directoryVisibleRows * rowH - 7);
    float trackH = directoryScrollbar.height;
    float thumbH = totalRows > 0 ? trackH * std::min(1.0f,
        static_cast<float>(directoryVisibleRows) / totalRows) : trackH;
    thumbH = std::min(trackH, std::max(32.0f, thumbH));
    float travel = trackH - thumbH;
    float ratio = directoryMaxRow > 0 ? static_cast<float>(directoryPage) / directoryMaxRow : 0;
    directoryThumb.set(directoryScrollbar.x, top + travel * ratio, 12, thumbH);
    panel(directoryScrollbar.x, top, 12, trackH, PANEL2, 6);
    panel(directoryThumb.x, directoryThumb.y, 12, thumbH,
          directoryMaxRow > 0 ? TEAL : BORDER, 6);

    std::string range = count == 0 ? "Showing 0 of 0" :
        "Showing " + std::to_string(first + 1) + "-" + std::to_string(last) + " of " + std::to_string(count);
    write(smallFont, "Scroll or drag the scrollbar to explore", x, canvasH - 65, MUTED);
    write(smallFont, range, x + w - smallFont.stringWidth(range), canvasH - 65, TEAL);
}

void ofApp::scrollDirectory(int rows) {
    directoryPage = std::max(0, std::min(directoryMaxRow, directoryPage + rows));
}

void ofApp::positionDirectoryScrollbar(float y) {
    float travel = directoryScrollbar.height - directoryThumb.height;
    if (travel <= 0 || directoryMaxRow <= 0) return;
    float ratio = ofClamp((y - scrollbarGrab - directoryScrollbar.y) / travel, 0.0f, 1.0f);
    directoryPage = static_cast<int>(ratio * directoryMaxRow + 0.5f);
}

void ofApp::drawHistory() {
    float x = contentX;
    float w = contentW;

    write(
        headingFont,
        "Recently explored countries",
        x, 222, WHITE
    );

    button(
        ofRectangle(
            x + w - 120, 199, 120, 34
        ),
        "Clear history",
        ofColor(100, 42, 61),
        "clear-history"
    );

    if (history.empty()) {
        panel(x, 250, w, 180, PANEL);

        write(
            bodyFont,
            "Your recent searches will appear here.",
            x + 25, 300, MUTED
        );

        return;
    }

    int maxRows = std::max(
        1,
        static_cast<int>(
            (canvasH - 320) / 50
        )
    );

    for (
        size_t i = 0;
        i < history.size() &&
        i < static_cast<size_t>(maxRows);
        ++i
    ) {
        float y = 250 + i * 50;

        ofRectangle r(x, y, w, 42);

        panel(x, y, w, 42, PANEL);

        write(
            labelFont,
            std::to_string(i + 1),
            x + 15, y + 26, TEAL
        );

        write(
            bodyFont,
            history[i],
            x + 55, y + 26, WHITE
        );

        write(
            smallFont,
            "Open country profile",
            x + w - 150,
            y + 26, MUTED
        );

        targets.push_back({
            r, "country", history[i]
        });
    }
}

// ============================================================
// AUTOCOMPLETE
// ============================================================

void ofApp::updateSuggestions() {
    suggestions.clear();

    if (
        searchText.empty() ||
        activePage != "Explore"
    )
        return;

    std::string q =
        ofToLower(searchText);

    // Prioritise matching prefixes.
    for (const auto& item : directory) {
        std::string name =
            ofToLower(item.name);

        if (
            name.rfind(q, 0) == 0 ||
            ofToLower(item.code) == q ||
            ofToLower(item.alpha3) == q
        ) {
            suggestions.push_back(item);
        }

        if (suggestions.size() >= 5)
            return;
    }

    for (const auto& item : directory) {
        bool matches =
            ofToLower(item.name).find(q)
            != std::string::npos;

        for (const auto& alias : item.aliases) {
            if (
                ofToLower(alias).find(q)
                != std::string::npos
            )
                matches = true;
        }

        if (!matches)
            continue;

        bool exists = false;

        for (const auto& current : suggestions) {
            if (current.code == item.code)
                exists = true;
        }

        if (!exists)
            suggestions.push_back(item);

        if (suggestions.size() >= 5)
            return;
    }
}

void ofApp::drawSuggestions() {
    if (
        !focused ||
        loading ||
        suggestions.empty() ||
        searchText.empty() ||
        activePage != "Explore"
    )
        return;

    float x = searchBounds.x;
    float y = 141;
    float w = searchBounds.width;

    panel(
        x, y, w,
        12 + suggestions.size() * 35,
        ofColor(7, 15, 26), 10
    );

    for (
        size_t i = 0;
        i < suggestions.size();
        ++i
    ) {
        const auto& item = suggestions[i];

        ofRectangle r(
            x + 5,
            y + 6 + i * 35,
            w - 10, 32
        );

        bool hover = r.inside(
            ofGetMouseX() / scale,
            ofGetMouseY() / scale
        );

        panel(
            r.x, r.y,
            r.width, r.height,
            hover ? PANEL2 : PANEL, 5
        );

        write(
            labelFont, item.code,
            r.x + 12, r.y + 21, TEAL
        );

        write(
            bodyFont,
            fit(
                item.name,
                bodyFont, r.width - 85
            ),
            r.x + 54, r.y + 21, WHITE
        );

        targets.push_back({
            r, "country", item.name
        });
    }
}

// ============================================================
// FOOTER
// ============================================================

void ofApp::drawFooter() {
    float y = canvasH - 42;

    ofSetColor(BORDER);

    ofDrawLine(
        contentX, y,
        contentX + contentW, y
    );

    ofSetColor(
        hasError ? RED : GREEN
    );

    ofDrawCircle(
        contentX + 5, y + 21, 4
    );

    std::string message =
        activePage == "Directory"
        ? directoryStatus
        : statusMessage;

    write(
        smallFont,
        fit(message, smallFont, contentW - 270),
        contentX + 17,
        y + 25,
        hasError ? RED : MUTED
    );

    std::string right =
        "Ctrl+F Search  |  F11 Fullscreen";

    write(
        smallFont,
        right,

        contentX + contentW -
        smallFont.stringWidth(right),

        y + 25,
        MUTED
    );
}

// ============================================================
// TEXT EDITING AND KEYBOARD SHORTCUTS
// ============================================================

void ofApp::eraseSelection() {
    size_t left =
        std::min(cursor, selectionAnchor);

    size_t right =
        std::max(cursor, selectionAnchor);

    if (right > left) {
        searchText.erase(left, right - left);
        cursor = left;
        selectionAnchor = cursor;
    }
}

void ofApp::insertText(
    const std::string& text
) {
    eraseSelection();

    // Keep keyboard input single-line and predictable.
    std::string clean;

    for (unsigned char c : text) {
        if (c >= 32 && c <= 126)
            clean += static_cast<char>(c);
    }

    size_t remaining =
        searchText.size() < 120
        ? 120 - searchText.size()
        : 0;

    clean = clean.substr(0, remaining);

    searchText.insert(cursor, clean);

    cursor += clean.size();
    selectionAnchor = cursor;
}

void ofApp::moveCursor(
    size_t position, bool selecting
) {
    cursor = std::min(
        position, searchText.size()
    );

    if (!selecting)
        selectionAnchor = cursor;
}

void ofApp::keyPressed(int key) {
    bool ctrl =
        ofGetKeyPressed(OF_KEY_CONTROL);

    bool shift =
        ofGetKeyPressed(OF_KEY_SHIFT);

    if (key == OF_KEY_F11) {
        ofToggleFullscreen();
        return;
    }

    if (
        ctrl &&
        (key == 'f' || key == 'F' || key == 6)
    ) {
        focused = true;
        cursor = searchText.size();
        selectionAnchor = 0;
        updateSuggestions();
        return;
    }

    if (key == OF_KEY_ESC) {
        focused = false;
        suggestions.clear();
        return;
    }

    if (activePage == "Directory" && !focused) {
        if (key == OF_KEY_UP) { scrollDirectory(-1); return; }
        if (key == OF_KEY_DOWN) { scrollDirectory(1); return; }
        if (key == OF_KEY_PAGE_UP) { scrollDirectory(-directoryVisibleRows); return; }
        if (key == OF_KEY_PAGE_DOWN) { scrollDirectory(directoryVisibleRows); return; }
        if (key == OF_KEY_HOME) { directoryPage = 0; return; }
        if (key == OF_KEY_END) { directoryPage = directoryMaxRow; return; }
    }
    if (!focused)
        return;

    if (ctrl) {
        if (key == 'a' || key == 'A' || key == 1) {
            selectionAnchor = 0;
            cursor = searchText.size();
        }

        else if (
            key == 'c' || key == 'C' || key == 3
        ) {
            size_t left =
                std::min(cursor, selectionAnchor);

            size_t right =
                std::max(cursor, selectionAnchor);

            if (right > left)
                ofSetClipboardString(
                    searchText.substr(
                        left, right - left
                    )
                );
        }

        else if (
            key == 'x' || key == 'X' || key == 24
        ) {
            size_t left =
                std::min(cursor, selectionAnchor);

            size_t right =
                std::max(cursor, selectionAnchor);

            if (right > left) {
                ofSetClipboardString(
                    searchText.substr(
                        left, right - left
                    )
                );

                eraseSelection();
            }
        }

        else if (
            key == 'v' || key == 'V' || key == 22
        ) {
            insertText(
                ofGetClipboardString()
            );
        }

        updateSuggestions();
        directoryPage = 0;
        return;
    }

    if (key == OF_KEY_RETURN) {
        searchCountry(searchText);
        return;
    }

    if (key == OF_KEY_LEFT) {
        if (!shift && cursor != selectionAnchor)
            moveCursor(
                std::min(cursor, selectionAnchor),
                false
            );
        else
            moveCursor(
                cursor > 0 ? cursor - 1 : 0,
                shift
            );
    }

    else if (key == OF_KEY_RIGHT) {
        if (!shift && cursor != selectionAnchor)
            moveCursor(
                std::max(cursor, selectionAnchor),
                false
            );
        else
            moveCursor(cursor + 1, shift);
    }

    else if (key == OF_KEY_HOME) {
        moveCursor(0, shift);
    }

    else if (key == OF_KEY_END) {
        moveCursor(searchText.size(), shift);
    }

    else if (key == OF_KEY_BACKSPACE) {
        if (cursor != selectionAnchor)
            eraseSelection();

        else if (cursor > 0) {
            searchText.erase(cursor - 1, 1);
            --cursor;
            selectionAnchor = cursor;
        }
    }

    else if (key == OF_KEY_DEL) {
        if (cursor != selectionAnchor)
            eraseSelection();

        else if (cursor < searchText.size())
            searchText.erase(cursor, 1);
    }

    else if (key >= 32 && key <= 126) {
        insertText(
            std::string(
                1, static_cast<char>(key)
            )
        );
    }

    directoryPage = 0;
    updateSuggestions();
}

// ============================================================
// MOUSE INTERACTION
// ============================================================

void ofApp::mousePressed(
    int x, int y, int buttonCode
) {
    if (buttonCode != OF_MOUSE_BUTTON_LEFT)
        return;

    float mx = x / scale;
    float my = y / scale;

    if (activePage == "Directory" && directoryScrollbar.inside(mx, my)) {
        focused = false;
        draggingDirectoryScrollbar = true;
        scrollbarGrab = directoryThumb.inside(mx, my)
            ? my - directoryThumb.y : directoryThumb.height / 2;
        positionDirectoryScrollbar(my);
        return;
    }

    if (searchBounds.inside(mx, my)) {
        focused = true;

        float target =
            mx - searchBounds.x - 42;

        size_t position = 0;

        while (
            position < searchText.size() &&
            bodyFont.stringWidth(
                searchText.substr(0, position + 1)
            ) < target
        ) {
            ++position;
        }

        cursor = position;
        selectionAnchor = cursor;
        updateSuggestions();

        return;
    }

    focused = false;

    // Reverse iteration gives autocomplete priority
    // over the underlying interface.
    for (
        auto it = targets.rbegin();
        it != targets.rend();
        ++it
    ) {
        if (!it->bounds.inside(mx, my))
            continue;

        std::string action = it->action;
        std::string value = it->value;

        suggestions.clear();

        if (action == "country") {
            searchCountry(value);
        }

        else if (action == "search") {
            searchCountry(searchText);
        }

        else if (action == "reset") {
            resetSearch();
        }

        else if (action == "page") {
            activePage = value;
            directoryPage = 0;

            if (value == "Directory") {
                searchText.clear();
                cursor = 0;
                selectionAnchor = 0;

                if (
                    !directoryReady &&
                    !directoryLoading
                )
                    loadDirectory();
            }
        }

        else if (action == "region") {
            activeRegion = value;
            activePage = "Directory";

            searchText.clear();
            cursor = 0;
            selectionAnchor = 0;

            directoryPage = 0;
        }

        else if (action == "reload") {
            if (!directoryLoading)
                loadDirectory();
        }

        else if (action == "previous") {
            directoryPage =
                std::max(0, directoryPage - 1);
        }

        else if (action == "next") {
            ++directoryPage;
        }

        else if (action == "clear-history") {
            history.clear();
        }

        return;
    }

    suggestions.clear();
}

void ofApp::mouseScrolled(int x, int y, float scrollX, float scrollY) {
    if (activePage != "Directory" || x / scale < contentX) return;
    if (scrollY < 0) scrollDirectory(std::max(1, static_cast<int>(-scrollY)));
    else if (scrollY > 0) scrollDirectory(-std::max(1, static_cast<int>(scrollY)));
}

void ofApp::mouseDragged(int x, int y, int button) {
    if (draggingDirectoryScrollbar && activePage == "Directory")
        positionDirectoryScrollbar(y / scale);
}

void ofApp::mouseReleased(int x, int y, int button) {
    draggingDirectoryScrollbar = false;
}

int ofApp::sendRequest(
    const std::string& url,
    const std::string& name,
    bool authenticated
) {
    ofHttpRequest request(url, name);

    if (authenticated) {
        request.headers["Authorization"] =
            "Bearer " + apiKey;

        request.headers["Accept"] =
            "application/json";
    }

    return httpLoader.handleRequestAsync(
        request
    );
}

// ============================================================
// PAGINATED COUNTRY DIRECTORY
// ============================================================

void ofApp::loadDirectory() {
    if (
        directoryLoading ||
        apiKey.empty()
    )
        return;

    directory.clear();

    directoryOffset = 0;
    directoryTotal = 0;
    directoryPage = 0;

    directoryReady = false;
    directoryLoading = true;

    requestDirectoryPage();
}

void ofApp::requestDirectoryPage() {
    directoryStarted =
        ofGetElapsedTimef();

    directoryStatus =
        "Loading country directory: " +
        std::to_string(directory.size());

    std::string url =
        API +
        "?limit=100&offset=" +
        std::to_string(directoryOffset) +
        "&response_fields="
        "names.common,names.alternates,"
        "codes.alpha_2,codes.alpha_3,region";

    directoryRequest =
        sendRequest(
            url, "directory-page"
        );

    if (directoryRequest < 0) {
        directoryLoading = false;

        directoryStatus =
            "Unable to load directory.";
    }
}

void ofApp::processDirectory(
    const ofJson& root
) {
    const auto* objects =
        getObjects(root);

    if (objects == nullptr) {
        directoryLoading = false;

        directoryStatus =
            "Unexpected directory response.";

        return;
    }

    for (const auto& item : *objects) {
        if (
            !item.contains("names") ||
            !item.contains("codes")
        )
            continue;

        CountryEntry entry;

        entry.name =
            safeString(
                item["names"], "common"
            );

        entry.code =
            safeString(
                item["codes"], "alpha_2"
            );

        entry.alpha3 =
            safeString(
                item["codes"], "alpha_3"
            );

        entry.region =
            safeString(
                item, "region", "Other"
            );

        if (
            item["names"].contains("alternates") &&
            item["names"]["alternates"].is_array()
        ) {
            for (
                const auto& alias :
                item["names"]["alternates"]
            ) {
                if (alias.is_string())
                    entry.aliases.push_back(
                        alias.get<std::string>()
                    );
            }
        }

        if (
            entry.name.empty() ||
            entry.code.empty()
        )
            continue;

        bool duplicate = false;

        for (const auto& existing : directory) {
            if (existing.code == entry.code && existing.name == entry.name)
                duplicate = true;
        }

        if (!duplicate)
            directory.push_back(entry);
    }

    std::sort(
        directory.begin(),
        directory.end(),

        [](const CountryEntry& a,
           const CountryEntry& b) {
            return a.name < b.name;
        }
    );

    bool more = objects->size() >= 100;

    if (
        root.contains("data") &&
        root["data"].is_object() &&
        root["data"].contains("meta")
    ) {
        const auto& meta =
            root["data"]["meta"];

        if (
            meta.contains("total") &&
            meta["total"].is_number_integer()
        )
            directoryTotal =
                meta["total"].get<int>();

        if (
            meta.contains("more") &&
            meta["more"].is_boolean()
        )
            more = meta["more"].get<bool>();
    }

    directoryOffset +=
        static_cast<int>(objects->size());

    if (
        more &&
        !objects->empty() &&
        directoryOffset < 2000
    ) {
        requestDirectoryPage();
    }

    else {
        directoryLoading = false;
        directoryRequest = -1;

        directoryReady =
            !directory.empty() &&
            !more &&
            (
                directoryTotal == 0 ||
                directory.size() ==
                    static_cast<size_t>(directoryTotal)
            );

        directoryStatus = std::to_string(directory.size()) +
            (directoryReady ? " country records synchronised." :
            " records loaded; API total: " +
            (directoryTotal > 0 ? std::to_string(directoryTotal) : std::string("unknown")) +
            "; rows received: " + std::to_string(directoryOffset));
    }

    updateSuggestions();
}

// ============================================================
// COUNTRY SEARCH
// ============================================================

void ofApp::searchCountry(
    const std::string& query
) {
    if (loading)
        return;

    size_t start =
        query.find_first_not_of(" \t");

    size_t end =
        query.find_last_not_of(" \t");

    activePage = "Explore";
    focused = false;
    suggestions.clear();

    if (start == std::string::npos) {
        hasResult = false;
        hasError = true;

        statusMessage =
            "Please enter a country name.";

        return;
    }

    if (apiKey.empty()) {
        hasResult = false;
        hasError = true;

        statusMessage =
            "API key is not configured.";

        return;
    }

    requestedCountry = query.substr(start, end - start + 1);

    // Prefer exact country names/codes/aliases. Ambiguous text opens the directory.
    std::string needle = ofToLower(requestedCountry);
    bool exact = false;
    int partial = 0;
    for (const auto& entry : directory) {
        bool match = ofToLower(entry.name) == needle ||
                     ofToLower(entry.code) == needle || ofToLower(entry.alpha3) == needle;
        bool contains = ofToLower(entry.name).find(needle) != std::string::npos;
        for (const auto& alias : entry.aliases) {
            if (ofToLower(alias) == needle) match = true;
            if (ofToLower(alias).find(needle) != std::string::npos) contains = true;
        }
        if (match) exact = true;
        if (contains) ++partial;
    }
    if (!exact && partial > 1) {
        searchText = requestedCountry;
        cursor = searchText.size();
        selectionAnchor = cursor;
        activePage = "Directory";
        activeRegion = "All regions";
        directoryPage = 0;
        hasError = false;
        statusMessage = "Choose a matching country from the directory.";
        return;
    }

    searchText = requestedCountry;
    cursor = searchText.size();
    selectionAnchor = cursor;

    if (flagRequest >= 0)
        httpLoader.remove(flagRequest);

    flagRequest = -1;

    countryFlag.clear();

    flagLoaded = false;
    loading = true;
    hasError = false;
    hasResult = false;

    requestStarted =
        ofGetElapsedTimef();

    statusMessage =
        "Retrieving country information...";

    // Use the complete directory to resolve names and codes.
    std::string exactCode;

    std::string q =
        ofToLower(requestedCountry);

    for (const auto& entry : directory) {
        bool match =
            ofToLower(entry.name) == q ||
            ofToLower(entry.code) == q ||
            ofToLower(entry.alpha3) == q;

        for (const auto& alias : entry.aliases) {
            if (ofToLower(alias) == q)
                match = true;
        }

        if (match) {
            exactCode = entry.code;
            break;
        }
    }

    std::string url;

    if (!exactCode.empty()) {
        url =
            API +
            "?codes.alpha_2=" +
            encodeUrl(exactCode) +
            "&limit=100";
    }

    else {
        url =
            API +
            "?q=" +
            encodeUrl(requestedCountry) +
            "&limit=100";
    }

    profileRequest =
        sendRequest(
            url, "country-profile"
        );

    if (profileRequest < 0) {
        loading = false;
        hasError = true;

        statusMessage =
            "Unable to start country search.";
    }
}

void ofApp::resetSearch() {
    if (profileRequest >= 0)
        httpLoader.remove(profileRequest);

    if (flagRequest >= 0)
        httpLoader.remove(flagRequest);

    profileRequest = -1;
    flagRequest = -1;

    countryFlag.clear();
    country = CountryProfile();

    searchText.clear();
    suggestions.clear();

    cursor = 0;
    selectionAnchor = 0;

    directoryPage = 0;

    hasResult = false;
    hasError = false;
    loading = false;
    flagLoaded = false;
    focused = true;

    statusMessage =
        "Discover countries around the world.";
}

// ============================================================
// NETWORK RESPONSES
// ============================================================

void ofApp::urlResponse(
    ofHttpResponse& response
) {
    int id = response.request.getId();

    if (
        flagRequest >= 0 &&
        id == flagRequest
    ) {
        flagRequest = -1;

        if (response.status == 200)
            flagLoaded =
                countryFlag.load(response.data);

        return;
    }

    if (
        directoryRequest >= 0 &&
        id == directoryRequest
    ) {
        directoryRequest = -1;

        if (response.status != 200) {
            directoryLoading = false;

            directoryStatus =
                "Directory HTTP error: " +
                std::to_string(response.status);

            return;
        }

        try {
            processDirectory(
                ofJson::parse(
                    response.data.getText()
                )
            );
        }
        catch (const std::exception&) {
            directoryLoading = false;

            directoryStatus =
                "Unable to read directory data.";
        }

        return;
    }

    if (
        profileRequest < 0 ||
        id != profileRequest
    )
        return;

    profileRequest = -1;
    loading = false;

    if (response.status != 200) {
        hasResult = false;
        hasError = true;

        if (response.status == 401 ||
            response.status == 403) {

            statusMessage =
                "API authentication or access failed.";
        }

        else if (response.status == 429) {
            statusMessage =
                "API request limit reached.";
        }

        else if (response.status == 404) {
            statusMessage =
                "Country not found.";
        }

        else {
            statusMessage =
                "Network or API error: " +
                std::to_string(response.status);
        }

        return;
    }

    try {
        processProfile(
            ofJson::parse(
                response.data.getText()
            )
        );
    }
    catch (const std::exception&) {
        hasResult = false;
        hasError = true;

        statusMessage =
            "Unable to process country information.";
    }
}

// ============================================================
// JSON PROFILE PROCESSING
// ============================================================

void ofApp::processProfile(
    const ofJson& root
) {
    const auto* objects =
        getObjects(root);

    if (
        objects == nullptr ||
        objects->empty()
    ) {
        hasResult = false;
        hasError = true;

        statusMessage =
            "No matching country found.";

        return;
    }

    const ofJson* selected = nullptr;

    std::string query =
        ofToLower(requestedCountry);

    // Priority one: exact common name.
    for (const auto& item : *objects) {
        if (!item.contains("names"))
            continue;

        if (
            ofToLower(
                safeString(
                    item["names"], "common"
                )
            ) == query
        ) {
            selected = &item;
            break;
        }
    }

    // Priority two: recognised aliases and ISO codes.
    if (selected == nullptr) {
        for (const auto& item : *objects) {
            bool match = false;

            if (item.contains("names")) {
                const auto& names = item["names"];

                match =
                    ofToLower(
                        safeString(names, "official")
                    ) == query;

                if (
                    names.contains("alternates") &&
                    names["alternates"].is_array()
                ) {
                    for (
                        const auto& alias :
                        names["alternates"]
                    ) {
                        if (
                            alias.is_string() &&
                            ofToLower(
                                alias.get<std::string>()
                            ) == query
                        )
                            match = true;
                    }
                }
            }

            if (item.contains("codes")) {
                const auto& codes = item["codes"];

                if (
                    ofToLower(
                        safeString(codes, "alpha_2")
                    ) == query ||
                    ofToLower(
                        safeString(codes, "alpha_3")
                    ) == query
                )
                    match = true;
            }

            if (match) {
                selected = &item;
                break;
            }
        }
    }

    // Priority three: a unique partial country-name match.
    if (selected == nullptr) {
        int matches = 0;
        const ofJson* candidate = nullptr;

        for (const auto& item : *objects) {
            if (!item.contains("names"))
                continue;

            std::string name = ofToLower(
                safeString(
                    item["names"], "common"
                )
            );

            if (
                name.find(query)
                != std::string::npos
            ) {
                candidate = &item;
                ++matches;
            }
        }

        if (matches == 1)
            selected = candidate;
    }

    if (selected == nullptr) {
        hasResult = false;
        hasError = true;

        statusMessage =
            "No unique country match. Try the directory.";

        return;
    }

    const auto& d = *selected;

    CountryProfile p;

    p.name =
        safeString(
            d["names"], "common", "Unknown"
        );

    p.officialName =
        safeString(
            d["names"], "official", p.name
        );

    p.region =
        safeString(d, "region", "Not available");

    p.subregion =
        safeString(d, "subregion", "Not available");

    p.capital = d.contains("capitals")
        ? joinNames(d["capitals"])
        : "Not available";

    p.languages = d.contains("languages")
        ? joinNames(d["languages"])
        : "Not available";

    p.population = "Not available";

    if (
        d.contains("population") &&
        d["population"].is_number()
    )
        p.population =
            formatNumber(
                d["population"].get<long long>()
            );

    p.currency = "Not available";

    if (
        d.contains("currencies") &&
        d["currencies"].is_array()
    ) {
        std::string currencies;

        for (const auto& c : d["currencies"]) {
            std::string name =
                safeString(c, "name");

            std::string code =
                safeString(c, "code");

            if (name.empty())
                continue;

            if (!currencies.empty())
                currencies += ", ";

            currencies += name;

            if (!code.empty())
                currencies += " (" + code + ")";
        }

        if (!currencies.empty())
            p.currency = currencies;
    }

    p.area = "Not available";

    if (
        d.contains("area") &&
        d["area"].contains("kilometers") &&
        d["area"]["kilometers"].is_number()
    ) {
        double a =
            d["area"]["kilometers"].get<double>();

        if (a >= 1)
            p.area =
                formatNumber(
                    static_cast<long long>(a)
                ) + " km\xC2\xB2";

        else {
            std::ostringstream out;
            out << a << " km\xC2\xB2";
            p.area = out.str();
        }
    }

    if (d.contains("codes")) {
        p.code =
            safeString(
                d["codes"], "alpha_2"
            ) +
            " / " +
            safeString(
                d["codes"], "alpha_3"
            );
    }

    if (d.contains("descriptions"))
        p.description =
            safeString(
                d["descriptions"], "short"
            );

    if (d.contains("flag"))
        p.flagUrl =
            safeString(
                d["flag"], "url_png"
            );

    p.callingCode = "Not available";

    if (
        d.contains("calling_codes") &&
        d["calling_codes"].is_array()
    ) {
        std::string codes;

        for (const auto& c : d["calling_codes"]) {
            if (!c.is_string())
                continue;

            std::string value =
                c.get<std::string>();

            if (value.empty())
                continue;

            if (!codes.empty())
                codes += ", ";

            codes += "+" + value;
        }

        if (!codes.empty())
            p.callingCode = codes;
    }

    p.drivingSide =
        d.contains("cars")
        ? safeString(
            d["cars"],
            "driving_side",
            "Not available"
        )
        : "Not available";

    if (!p.drivingSide.empty())
        p.drivingSide[0] =
            static_cast<char>(
                std::toupper(
                    static_cast<unsigned char>(
                        p.drivingSide[0]
                    )
                )
            );

    country = p;

    hasResult = true;
    hasError = false;

    statusMessage =
        "Country information retrieved successfully.";

    searchText = country.name;
    cursor = searchText.size();
    selectionAnchor = cursor;

    history.erase(
        std::remove(
            history.begin(),
            history.end(),
            country.name
        ),
        history.end()
    );

    history.insert(
        history.begin(), country.name
    );

    if (history.size() > 8)
        history.resize(8);

    // The private API key is not sent to the image server.
    if (
        p.flagUrl.rfind(
            "https://flags.restcountries.com/",
            0
        ) == 0
    ) {
        flagRequest =
            sendRequest(
                p.flagUrl,
                "country-flag",
                false
            );
    }
}

// ============================================================
// JSON AND FORMATTING HELPERS
// ============================================================

const ofJson* ofApp::getObjects(
    const ofJson& root
) {
    if (root.is_array())
        return &root;

    if (root.contains("data")) {
        const auto& data = root["data"];

        if (data.is_array())
            return &data;

        if (
            data.is_object() &&
            data.contains("objects") &&
            data["objects"].is_array()
        )
            return &data["objects"];
    }

    if (
        root.contains("objects") &&
        root["objects"].is_array()
    )
        return &root["objects"];

    return nullptr;
}

std::string ofApp::safeString(
    const ofJson& object,
    const std::string& key,
    const std::string& fallback
) {
    if (
        object.is_object() &&
        object.contains(key) &&
        object[key].is_string()
    ) {
        std::string value =
            object[key].get<std::string>();

        if (!value.empty())
            return value;
    }

    return fallback;
}

std::string ofApp::joinNames(
    const ofJson& items
) {
    if (!items.is_array())
        return "Not available";

    std::string result;

    for (const auto& item : items) {
        std::string name =
            safeString(item, "name");

        if (name.empty())
            continue;

        if (!result.empty())
            result += ", ";

        result += name;
    }

    return result.empty()
        ? "Not available"
        : result;
}

std::string ofApp::encodeUrl(
    const std::string& text
) {
    std::ostringstream out;

    out << std::hex << std::uppercase;

    for (unsigned char c : text) {
        if (
            std::isalnum(c) ||
            c == '-' || c == '_' ||
            c == '.' || c == '~'
        ) {
            out << c;
        }
        else {
            out << '%'
                << std::setw(2)
                << std::setfill('0')
                << static_cast<int>(c);
        }
    }

    return out.str();
}

std::string ofApp::formatNumber(
    long long number
) {
    std::string value =
        std::to_string(number);

    int pos =
        static_cast<int>(value.size()) - 3;

    while (pos > 0) {
        value.insert(pos, ",");
        pos -= 3;
    }

    return value;
}

std::string ofApp::fit(
    const std::string& text,
    ofTrueTypeFont& font,
    float width
) {
    if (font.stringWidth(text) <= width)
        return text;

    std::string result = text;

    while (
        !result.empty() &&
        font.stringWidth(result + "...")
        > width
    ) {
        size_t pos = result.size() - 1;

        // Remove a full UTF-8 character.
        while (
            pos > 0 &&
            (
                static_cast<unsigned char>(
                    result[pos]
                ) & 0xC0
            ) == 0x80
        )
            --pos;

        result.erase(pos);
    }

    return result + "...";
}

std::vector<std::string> ofApp::wrap(
    const std::string& text,
    ofTrueTypeFont& font,
    float width
) {
    std::vector<std::string> lines;

    std::istringstream input(text);

    std::string word;
    std::string line;

    while (input >> word) {
        std::string candidate =
            line.empty()
            ? word
            : line + " " + word;

        if (
            font.stringWidth(candidate)
            <= width
        ) {
            line = candidate;
        }
        else {
            if (!line.empty())
                lines.push_back(line);

            line = fit(word, font, width);
        }
    }

    if (!line.empty())
        lines.push_back(line);

    return lines;
}
