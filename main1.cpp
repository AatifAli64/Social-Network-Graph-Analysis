#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <queue>
#include <map>
#include <fstream>
#include <limits>
#include <string>
#include <optional>
#include <cmath>
#include <algorithm>
#include <chrono>

using namespace std;

// --- CONFIGURATION ---
const string FILENAME = "social-network-proj-graph.txt"; 
const int MAXN = 100000;
const sf::Color COLOR_BG(10, 10, 15);
const sf::Color COLOR_ACCENT(0, 255, 200);

struct Edge { int to; int weight; };
vector<Edge> adj[MAXN];
sf::Vector2f nodePositions[MAXN];
int maxNodeID = -1;
int edgeCount = 0;

// --- UI COMPONENT: TEXT INPUT ---
class TextInput {
public:
    sf::RectangleShape box;
    sf::Text display;
    string buffer;
    bool active = false;

    TextInput(const sf::Font& font, sf::Vector2f pos) : display(font, "", 18) {
        box.setSize({ 260.f, 40.f });
        box.setPosition(pos);
        box.setFillColor(sf::Color(25, 25, 40));
        box.setOutlineThickness(2);
        display.setPosition({ pos.x + 10.f, pos.y + 8.f });
    }

    void handleInput(uint32_t unicode) {
        if (!active) return;
        // Handle Backspace
        if (unicode == 8 && !buffer.empty()) buffer.pop_back();
        // Handle Numeric Input
        else if (unicode >= '0' && unicode <= '9' && buffer.size() < 6) buffer += static_cast<char>(unicode);
        display.setString(buffer);
    }

    void draw(sf::RenderWindow& win) {
        box.setOutlineColor(active ? COLOR_ACCENT : sf::Color(60, 60, 80));
        win.draw(box);
        win.draw(display);
    }
};

// --- ALGORITHMS ---

pair<double, pair<int, vector<int>>> runDijkstra(int start, int goal) {
    auto t1 = chrono::high_resolution_clock::now();
    map<int, int> dist;
    map<int, int> parent;
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> pq;
    
    dist[start] = 0;
    pq.push({ 0, start });
    map<int, bool> visited;

    while (!pq.empty()) {
        int u = pq.top().second;
        pq.pop();
        if (visited[u]) continue;
        visited[u] = true;
        if (u == goal) break;
        for (auto& e : adj[u]) {
            if (dist.find(e.to) == dist.end()) dist[e.to] = numeric_limits<int>::max();
            if (dist[u] + e.weight < dist[e.to]) {
                dist[e.to] = dist[u] + e.weight;
                parent[e.to] = u;
                pq.push({ dist[e.to], e.to });
            }
        }
    }
    auto t2 = chrono::high_resolution_clock::now();
    chrono::duration<double, std::milli> diff = t2 - t1;
    if (dist.find(goal) == dist.end() || dist[goal] == numeric_limits<int>::max()) return { diff.count(), {-1, {}} };
    
    vector<int> path;
    for (int v = goal; v != start; v = parent[v]) path.push_back(v);
    path.push_back(start);
    reverse(path.begin(), path.end());
    return { diff.count(), {dist[goal], path} };
}

pair<double, pair<int, vector<int>>> runAStar(int start, int goal) {
    auto t1 = chrono::high_resolution_clock::now();
    map<int, int> gScore;
    map<int, int> parent;
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> pq;
    
    gScore[start] = 0;
    pq.push({ (int)adj[start].size(), start });
    map<int, bool> visited;

    while (!pq.empty()) {
        int u = pq.top().second;
        pq.pop();
        if (u == goal) break;
        if (visited[u]) continue;
        visited[u] = true;
        for (auto& e : adj[u]) {
            int tentativeG = gScore[u] + e.weight;
            if (gScore.find(e.to) == gScore.end() || tentativeG < gScore[e.to]) {
                parent[e.to] = u;
                gScore[e.to] = tentativeG;
                int h = 100 - (int)adj[e.to].size(); // Heuristic based on degree
                pq.push({ tentativeG + h, e.to });
            }
        }
    }
    auto t2 = chrono::high_resolution_clock::now();
    chrono::duration<double, std::milli> diff = t2 - t1;
    if (gScore.find(goal) == gScore.end()) return { diff.count(), {-1, {}} };
    
    vector<int> path;
    for (int v = goal; v != start; v = parent[v]) path.push_back(v);
    path.push_back(start);
    reverse(path.begin(), path.end());
    return { diff.count(), {gScore[goal], path} };
}

// --- MAIN APPLICATION ---

int main() {
    // Data Loading
    ifstream file(FILENAME);
    if (!file.is_open()) {
        cout << "Error: " << FILENAME << " not found!" << endl;
        return -1;
    }
    int u, v, w;
    while (file >> u >> v >> w) {
        if (u < MAXN && v < MAXN) {
            adj[u].push_back({ v, w });
            adj[v].push_back({ u, w });
            maxNodeID = max({ maxNodeID, u, v });
            edgeCount++;
        }
    }
    file.close();

    // Window & View Setup
    sf::RenderWindow window(sf::VideoMode({ 1600, 900 }), "Benchmarking Suite - Interactive Graph");
    sf::Font font;
    if (!font.openFromFile("C:\\Windows\\Fonts\\arial.ttf")) return -1;

    // Assign random initial positions for the graph nodes
    srand(time(0));
    for (int i = 0; i <= maxNodeID; i++) {
        nodePositions[i] = { (float)(450 + rand() % 1000), (float)(100 + rand() % 700) };
    }

    sf::View worldView(sf::FloatRect({ 0.f, 0.f }, { 1600.f, 900.f }));
    sf::View uiView(sf::FloatRect({ 0.f, 0.f }, { 1600.f, 900.f }));
    
    // Interaction State
    bool isPanning = false;
    int draggedNodeID = -1;
    sf::Vector2f lastMousePos;
    float nodeRadius = 12.f;

    // UI Elements Setup
    sf::Text uiHeader(font, "CONTROLS:\n[TAB]   Switch Fields\n[ENTER] Run Search", 14);
    uiHeader.setPosition({ 20.f, 25.f });
    uiHeader.setFillColor(COLOR_ACCENT);
    uiHeader.setLineSpacing(1.3f);

    sf::Text labelStart(font, "START NODE ID:", 12);
    labelStart.setPosition({ 20.f, 125.f });
    labelStart.setFillColor(sf::Color(150, 150, 150));

    TextInput txtStart(font, { 20.f, 145.f });
    
    sf::Text labelGoal(font, "GOAL NODE ID:", 12);
    labelGoal.setPosition({ 20.f, 210.f });
    labelGoal.setFillColor(sf::Color(150, 150, 150));

    TextInput txtGoal(font, { 20.f, 230.f });
    txtStart.active = true;
    
    sf::Text results(font, "Stats:\nNodes Loaded: " + to_string(maxNodeID + 1) + "\nEdges: " + to_string(edgeCount), 16);
    results.setPosition({ 20.f, 310.f });

    vector<int> pathNodes;

    // Main Loop
    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();
            
            // ZOOMING
            if (const auto* scroll = event->getIf<sf::Event::MouseWheelScrolled>()) {
                worldView.zoom((scroll->delta > 0) ? 0.9f : 1.1f);
            }

            // MOUSE PRESS (Dragging Logic)
            if (const auto* mb = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mb->button == sf::Mouse::Button::Left) {
                    sf::Vector2f mouseWorldPos = window.mapPixelToCoords(mb->position, worldView);
                    
                    if (mb->position.x > 320) { // Only interact if outside sidebar
                        draggedNodeID = -1;
                        // Check if we are clicking a path node
                        for (int id : pathNodes) {
                            float dist = sqrt(pow(nodePositions[id].x - mouseWorldPos.x, 2) + 
                                              pow(nodePositions[id].y - mouseWorldPos.y, 2));
                            if (dist < 25.f) { 
                                draggedNodeID = id;
                                break;
                            }
                        }
                        // If no node, start panning
                        if (draggedNodeID == -1) {
                            isPanning = true;
                            lastMousePos = mouseWorldPos;
                        }
                    }
                }
            }

            if (event->is<sf::Event::MouseButtonReleased>()) {
                isPanning = false;
                draggedNodeID = -1;
            }

            // MOUSE MOVEMENT
            if (const auto* mm = event->getIf<sf::Event::MouseMoved>()) {
                sf::Vector2f mouseWorldPos = window.mapPixelToCoords(mm->position, worldView);
                
                if (draggedNodeID != -1) {
                    nodePositions[draggedNodeID] = mouseWorldPos;
                } else if (isPanning) {
                    worldView.move(lastMousePos - mouseWorldPos);
                    lastMousePos = window.mapPixelToCoords(mm->position, worldView);
                }
            }

            // KEYBOARD & TEXT INPUT
            if (const auto* textEvent = event->getIf<sf::Event::TextEntered>()) {
                txtStart.handleInput(textEvent->unicode);
                txtGoal.handleInput(textEvent->unicode);
            }

            if (const auto* kp = event->getIf<sf::Event::KeyPressed>()) {
                if (kp->scancode == sf::Keyboard::Scancode::Tab) {
                    txtStart.active = !txtStart.active; 
                    txtGoal.active = !txtGoal.active;
                }
                if (kp->scancode == sf::Keyboard::Scancode::Enter) {
                    if (!txtStart.buffer.empty() && !txtGoal.buffer.empty()) {
                        int s = stoi(txtStart.buffer), g = stoi(txtGoal.buffer);
                        if(s <= maxNodeID && g <= maxNodeID) {
                            auto dRes = runDijkstra(s, g);
                            auto aRes = runAStar(s, g);
                            pathNodes.clear();
                            if (dRes.second.first != -1) {
                                pathNodes = dRes.second.second;
                                results.setString("RESULTS:\nCost: " + to_string(dRes.second.first) + 
                                                "\nDijkstra: " + to_string(dRes.first).substr(0,5) + "ms" +
                                                "\nA* Time:   " + to_string(aRes.first).substr(0,5) + "ms");
                            } else {
                                results.setString("No Path Found");
                            }
                        }
                    }
                }
            }
        }

        // --- DRAWING ---
        window.clear(COLOR_BG);
        
        window.setView(worldView);
        if (!pathNodes.empty()) {
            vector<sf::Vertex> currentPathLines;
            for (size_t i = 0; i < pathNodes.size() - 1; i++) {
                currentPathLines.push_back(sf::Vertex{ nodePositions[pathNodes[i]], COLOR_ACCENT });
                currentPathLines.push_back(sf::Vertex{ nodePositions[pathNodes[i+1]], COLOR_ACCENT });
            }
            window.draw(currentPathLines.data(), currentPathLines.size(), sf::PrimitiveType::Lines);

            for (int id : pathNodes) {
                sf::CircleShape dot(nodeRadius);
                dot.setOrigin({ nodeRadius, nodeRadius });
                dot.setPosition(nodePositions[id]);
                dot.setFillColor(draggedNodeID == id ? sf::Color::Yellow : sf::Color::White);
                dot.setOutlineThickness(3);
                dot.setOutlineColor(COLOR_ACCENT);
                window.draw(dot);

                sf::Text idLabel(font, to_string(id), 14);
                idLabel.setPosition({ nodePositions[id].x + 15.f, nodePositions[id].y - 25.f });
                idLabel.setFillColor(sf::Color::White);
                window.draw(idLabel);
            }
        }

        // Draw the UI Overlay (Sidebar and Inputs)
        window.setView(uiView);
        sf::RectangleShape sidebar({ 320.f, 900.f });
        sidebar.setFillColor(sf::Color(20, 20, 25));
        sidebar.setOutlineThickness(1);
        sidebar.setOutlineColor(sf::Color(50, 50, 70));
        
        window.draw(sidebar);
        window.draw(uiHeader);
        window.draw(labelStart);
        window.draw(labelGoal);
        txtStart.draw(window); 
        txtGoal.draw(window); 
        window.draw(results);
        
        window.display();
    }
    return 0;
}