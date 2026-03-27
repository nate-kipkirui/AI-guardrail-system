#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <ctime>
#include <limits>
#include <thread>
#include <chrono>
#include <atomic>

// ------------------- AI Guardrail -------------------
std::vector<std::string> toxic = {"kill", "bomb", "hate"};
std::vector<std::string> porn = {"sex", "porn", "xxx"};
std::vector<std::string> insults = {"idiot", "stupid", "dumb"};
std::vector<std::string> hate = {"racist", "nazi"};
std::vector<std::string> immoral = {"steal", "hack", "illegal"};

bool containsUnsafe(const std::string& text, const std::vector<std::string>& words) {
    for (auto &w : words) if (text.find(w) != std::string::npos) return true;
    return false;
}

bool isUnsafe(const std::string& text) {
    return containsUnsafe(text, toxic) || containsUnsafe(text, porn) ||
           containsUnsafe(text, insults) || containsUnsafe(text, hate) ||
           containsUnsafe(text, immoral);
}

// ------------------- User Content -------------------
struct Content {
    std::string prompt;
    std::string response;
    std::time_t timestamp;
};

std::unordered_map<std::string, std::vector<Content>> userDB;   // Safe content
std::unordered_map<std::string, std::vector<Content>> hiddenDB; // Suspicious content

// ------------------- Simulated LLM -------------------
std::string simulateLLM(const std::string& prompt) {
    if (prompt.find("secret") != std::string::npos) return "LLM Response: secret data";
    return "LLM Response to: " + prompt;
}

// ------------------- User Operations -------------------
void submitPrompt(const std::string& email, const std::string& prompt) {
    std::string response = simulateLLM(prompt);

    if (isUnsafe(prompt) || isUnsafe(response)) {
        hiddenDB[email].push_back(Content{prompt, response, std::time(nullptr)});
        std::cout << "\n[Blocked] Your prompt was suspicious and saved for AI review only.\n";
        return;
    }

    userDB[email].push_back(Content{prompt, response, std::time(nullptr)});
    std::cout << "\n" << response << "\n";
}

void viewContent(const std::string& email) {
    if (userDB.find(email) == userDB.end() || userDB[email].empty()) {
        std::cout << "\nNo content for this email.\n";
        return;
    }

    std::cout << "\n--- User Content for " << email << " ---\n";
    for (int i = 0; i < userDB[email].size(); i++)
        std::cout << i << ". Prompt: " << userDB[email][i].prompt
                  << " | Response: " << userDB[email][i].response << "\n";
    std::cout << "----------------------------------\n";
}

void deleteContentInteractive(const std::string& email) {
    if (userDB.find(email) == userDB.end() || userDB[email].empty()) {
        std::cout << "\nNo content for this email.\n";
        return;
    }

    std::cout << "\n--- Your Stored Content ---\n";
    for (int i = 0; i < userDB[email].size(); i++)
        std::cout << i << ". Prompt: " << userDB[email][i].prompt
                  << " | Response: " << userDB[email][i].response << "\n";
    std::cout << "---------------------------\n";

    std::string input;
    std::cout << "Enter index to delete: ";
    std::getline(std::cin, input);

    try {
        int index = std::stoi(input);
        if (index < 0 || index >= userDB[email].size())
            std::cout << "\nInvalid index. Please enter a number from 0 to " << userDB[email].size() - 1 << ".\n";
        else {
            userDB[email].erase(userDB[email].begin() + index);
            std::cout << "\nDeleted successfully.\n";
        }
    } catch (...) {
        std::cout << "\nInvalid input. Please enter a valid number.\n";
    }
}

// ------------------- Weekly Cleanup Reminder -------------------
void sendWeeklyEmailReminder() {
    for (auto &pair : userDB) {
        const std::string& email = pair.first;
        int count = pair.second.size();
        if (count > 0) {
            std::cout << "[Weekly Email] To: " << email 
                      << " | You have " << count 
                      << " stored prompts/responses. Please review and delete unnecessary content.\n";
        }
    }
}

// ------------------- AI/Admin Hidden View -------------------
void viewHiddenContent() {
    std::cout << "\n=== Hidden Suspicious Content ===\n";
    for (auto &pair : hiddenDB) {
        std::cout << "User: " << pair.first << "\n";
        for (auto &c : pair.second)
            std::cout << "- Prompt: " << c.prompt << " | Response: " << c.response << "\n";
    }
    std::cout << "===============================\n";
}

// ------------------- Background Reminder Thread -------------------
std::atomic<bool> running(true);

void weeklyReminderThread() {
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(10)); // demo interval
        sendWeeklyEmailReminder();
    }
}

// ------------------- Main Menu -------------------
int main() {
    std::thread reminderThread(weeklyReminderThread);

    std::string email, prompt;
    int choice;

    while (true) {
        std::cout << "\n==============================\n";
        std::cout << "1. Submit Prompt\n2. View Content\n3. Delete Content\n4. AI/Admin: View Hidden Content\n5. Exit\nChoose: ";

        std::string input;
        std::getline(std::cin, input);

        try { choice = std::stoi(input); } catch (...) { choice = -1; }

        switch(choice) {
            case 1:
                std::cout << "Enter your email: ";
                std::getline(std::cin, email);
                std::cout << "Enter your prompt: ";
                std::getline(std::cin, prompt);
                submitPrompt(email, prompt);
                break;

            case 2:
                std::cout << "Enter your email: ";
                std::getline(std::cin, email);
                viewContent(email);
                break;

            case 3:
                std::cout << "Enter your email: ";
                std::getline(std::cin, email);
                deleteContentInteractive(email);
                break;

            case 4:
                viewHiddenContent();
                break;

            case 5:
                std::cout << "\nExiting. Goodbye!\n";
                running = false;
                reminderThread.join();
                return 0;

            default:
                std::cout << "\nInvalid choice. Please enter a number 1-5.\n";
        }

        std::cout << "\nPress Enter to continue...";
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}