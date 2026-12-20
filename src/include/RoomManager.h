#ifndef ROOMMANAGER_H
#define ROOMMANAGER_H

#include "../model/room.h"
#include <string>
using namespace std;

class PatientManager;

class RoomManager
{
private:
    struct RoomNode
    {
        Room data;
        RoomNode *next;

        RoomNode(Room room)
        {
            data = room;
            next = nullptr;
        }
    };

    RoomNode *head;
    RoomNode *tail;

    int count;
    int nextRoomID;
    int maxRooms;

public:
    RoomManager(int limit = 10);
    ~RoomManager();

    RoomManager(const RoomManager &) = delete;
    RoomManager &operator=(const RoomManager &) = delete;

    bool addRoom();
    bool assignRoom(int roomID, int patientID, const PatientManager &patientManager);
    bool releaseRoom(int roomID);
    bool releasePatient(int patientID);
    bool removeRoom(int roomID);

    // Inspection & Query methods
    int getRoomCount() const { return count; }
    int getMaxRooms() const { return maxRooms; }
    Room *getRoomAt(int index) const;
    Room *findRoom(int roomID) const;
    int getAvailableCount() const;
    int getOccupiedCount() const;

    bool saveToFile(const string &filename = "rooms.txt") const;
    bool loadFromFile(const string &filename = "rooms.txt");
};

#endif
