#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <optional>
#include <algorithm>
#include <cmath>

using namespace std;

// --- CONFIGURATION ---
const int MAXN = 40000;
const string FILE_GRAPH = "social-network-proj-graph.txt";
const string FILE_INF   = "social-network-proj-Influences.txt";
const string FILE_LAB   = "social-network-proj-LABELS.txt";

const sf::Color COLOR_BG(10, 10, 15);
const sf::Color COLOR_START(0, 255, 230); 
const sf::Color COLOR_END(255, 0, 150);   

struct Edge {
    int to;
    Edge* next;
};

Edge* adj[MAXN];
int influence[MAXN];
string labels[MAXN];
int dp[MAXN];
int parentUser[MAXN];
bool visited[MAXN];
sf::Vector2f nodePositions[MAXN];

int dfs(int u) {
    if (visited[u]) return dp[u];
    visited[u] = true;
    dp[u] = 1;
    parentUser[u] = -1;

    for (Edge* e = adj[u]; e != nullptr; e = e->next) {
        int v = e->to;
        if (influence[v] > influence[u]) {
            int chain = 1 + dfs(v);
            if (chain > dp[u]) {
                dp[u] = chain;
                parentUser[u] = v;
            }
        }
    }
    return dp[u];
}

int main() {
    for (int i = 0; i < MAXN; i++) {
        adj[i] = nullptr; influence[i] = 0;
        labels[i] = "User_" + to_string(i);
        dp[i] = -1; visited[i] = false; parentUser[i] = -1;
    }

    ifstream gfile(FILE_GRAPH), ifile(FILE_INF), lfile(FILE_LAB);
    if (!gfile || !ifile) {
        cout << "Error: Files missing!" << endl;
        return -1;
    }

    int u, v, w, id, inf;
    int maxNode = 0;
    while (gfile >> u >> v >> w) {
        if (u < MAXN && v < MAXN) {
            adj[u] = new Edge{v, adj[u]};
            adj[v] = new Edge{u, adj[v]};
            maxNode = max({maxNode, u, v});
        }
    }
    while (ifile >> id >> inf) if (id < MAXN) influence[id] = inf;
    while (lfile >> id) {
        string name; getline(lfile, name);
        if (id < MAXN && !name.empty()) labels[id] = name.substr(1);
    }

    int bestUser = 0, bestLen = 0;
    for (int i = 0; i <= maxNode; i++) {
        int length = dfs(i);
        if (length > bestLen) {
            bestLen = length;
            bestUser = i;
        }
    }

    vector<int> chain;
    for (int curr = bestUser; curr != -1; curr = parentUser[curr]) {
        chain.push_back(curr);
    }

    sf::RenderWindow window(sf::VideoMode({1600, 900}), "Influence Chain - Interactive UI");
    sf::Font font;
    if (!font.openFromFile("C:\\Windows\\Fonts\\arial.ttf")) return -1;

    sf::View worldView(sf::FloatRect({0.f, 0.f}, {1600.f, 900.f}));
    sf::View uiView(sf::FloatRect({0.f, 0.f}, {1600.f, 900.f}));
    
    float spacing = 300.f;
    for (size_t i = 0; i < chain.size(); i++) {
        nodePositions[chain[i]] = { 200.f + (i * spacing), 450.f };
    }

    // INTERACTION VARIABLES
    int draggedNodeIdx = -1; 
    bool isPanning = false;
    sf::Vector2f lastMousePos;
    const float nodeRadius = 30.f;

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();

            // ZOOM
            if (const auto* scroll = event->getIf<sf::Event::MouseWheelScrolled>()) {
                worldView.zoom(scroll->delta > 0 ? 0.9f : 1.1f);
            }

            // MOUSE PRESS
            if (const auto* mb = event->getIf<sf::Event::MouseButtonPressed>()) {
                sf::Vector2f mouseWorldPos = window.mapPixelToCoords(mb->position, worldView);

                if (mb->button == sf::Mouse::Button::Left) {
                    draggedNodeIdx = -1;
                    for (int nodeID : chain) {
                        sf::Vector2f pos = nodePositions[nodeID];
                        float dist = std::sqrt(std::pow(pos.x - mouseWorldPos.x, 2) + std::pow(pos.y - mouseWorldPos.y, 2));
                        if (dist <= nodeRadius) {
                            draggedNodeIdx = nodeID;
                            break;
                        }
                    }
                    if (draggedNodeIdx == -1) {
                        isPanning = true;
                        lastMousePos = mouseWorldPos;
                    }
                }
            }

            // MOUSE RELEASE
            if (event->is<sf::Event::MouseButtonReleased>()) {
                draggedNodeIdx = -1;
                isPanning = false;
            }

            // MOUSE MOVE
            if (const auto* mm = event->getIf<sf::Event::MouseMoved>()) {
                sf::Vector2f mouseWorldPos = window.mapPixelToCoords(mm->position, worldView);

                if (draggedNodeIdx != -1) {
                    nodePositions[draggedNodeIdx] = mouseWorldPos;
                } else if (isPanning) {
                    worldView.move(lastMousePos - mouseWorldPos);
                    lastMousePos = window.mapPixelToCoords(mm->position, worldView);
                }
            }
        }

        window.clear(COLOR_BG);
        window.setView(worldView);

        // --- DRAW LINES (The lines will automatically follow nodePositions) ---
        for (size_t i = 0; i < chain.size() - 1; i++) {
            sf::Vertex line[] = {
                {nodePositions[chain[i]], sf::Color(80, 80, 100)},
                {nodePositions[chain[i+1]], sf::Color(80, 80, 100)}
            };
            window.draw(line, 2, sf::PrimitiveType::Lines);
        }

        // --- DRAW NODES ---
        for (size_t i = 0; i < chain.size(); i++) {
            int uID = chain[i];
            float t = (float)i / (chain.size() > 1 ? chain.size() - 1 : 1);
            sf::Color nodeCol((1-t)*COLOR_START.r + t*COLOR_END.r, (1-t)*COLOR_START.g + t*COLOR_END.g, (1-t)*COLOR_START.b + t*COLOR_END.b);

            sf::CircleShape node(nodeRadius);
            node.setOrigin({nodeRadius, nodeRadius});
            node.setPosition(nodePositions[uID]);
            node.setFillColor(nodeCol);
            node.setOutlineThickness(3);
            node.setOutlineColor(draggedNodeIdx == uID ? sf::Color::Yellow : sf::Color::White); // Highlight if dragging
            window.draw(node);

            sf::Text info(font, labels[uID] + "\nScore: " + to_string(influence[uID]), 14);
            info.setOrigin({info.getLocalBounds().size.x / 2.f, 0});
            info.setPosition({nodePositions[uID].x, nodePositions[uID].y + 40.f});
            window.draw(info);

            sf::Text idLabel(font, to_string(uID), 18);
            idLabel.setOrigin({idLabel.getLocalBounds().size.x / 2.f, idLabel.getLocalBounds().size.y / 2.f});
            idLabel.setPosition(nodePositions[uID]);
            idLabel.setFillColor(sf::Color::Black);
            window.draw(idLabel);
        }

        // --- UI OVERLAY ---
        window.setView(uiView);
        sf::RectangleShape banner({1600.f, 100.f});
        banner.setFillColor(sf::Color(20, 20, 30, 230));
        window.draw(banner);

        sf::Text title(font, "SOCIAL NETWORK ANALYSIS: LONGEST INFLUENCE CHAIN", 24);
        title.setPosition({30.f, 20.f});
        title.setFillColor(COLOR_START);
        window.draw(title);

        sf::Text stats(font, "Length: " + to_string(bestLen) + " | Left Click: Drag Node | Drag BG: Pan | Scroll: Zoom", 16);
        stats.setPosition({30.f, 60.f});
        window.draw(stats);

        window.display();
    }
    return 0;
}