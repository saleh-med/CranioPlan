#ifndef CRANIOPLAN_VOLUMEDATA_H
#define CRANIOPLAN_VOLUMEDATA_H

struct VolumeData
{
    int dimension[3];
    double spacing[3];
    double origin[3];
    std::vector<float> voxels;
};


#endif //CRANIOPLAN_VOLUMEDATA_H