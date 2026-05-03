#pragma once

#include <unordered_map> 
#include <iostream> 
#include <fstream>
#include <string>


struct NoteTable {
    std::unordered_map<std::string, double> table;
};

void FileParse(std::string path, NoteTable& notes) {
    std::ifstream in(path);
    std::string name;
    
    double value;

    while (in >> name >> value) {
        notes.table[name] = value;
    }
}

double GetFreq(const NoteTable& notes, const std::string& pitch) {
    auto it = notes.table.find(pitch);
    return it->second;
}