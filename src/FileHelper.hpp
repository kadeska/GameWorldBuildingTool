#pragma once

#include <iostream>
#include <fstream>

#include "ModelCommonData.hpp"

std::ofstream* file = nullptr;

int makeSaveFile() {

    // Open file for writing
    file = new std::ofstream("scene.save");

    // Check whether the file opened
    if (!file->is_open()) {
        std::cerr << "Unable to open file" << std::endl;
        return 1;
    }

    // Write data
    //*file << "" << std::endl;

    // Close the file
    file->close();

    std::cout << "File created successfully" << std::endl;

    return 0;
}

void writeModelDataToFile(const ModelData& modelData) {
    file = new std::ofstream("scene.save", std::fstream::app);

	if (file && file->is_open()) {
		*file << "ModelID: " << modelData.ID << std::endl;
		*file << "ModelDir: " << modelData.dir << std::endl;
		*file << "Position: (" << modelData.position.x << ", "
			<< modelData.position.y << ", "
			<< modelData.position.z << ")" << std::endl;
	}

    // Close the file
    file->close();
}