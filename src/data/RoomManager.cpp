#include "../include/RoomManager.h"
#include "../include/PatientManager.h"
#include <fstream>
#include <sstream>

RoomManager::RoomManager(int limit)
{
    head = nullptr;
    tail = nullptr;

    count = 0;
    nextRoomID = 1;

    if (limit <= 0)
        maxRooms = 10;
    else
        maxRooms = limit;
}

RoomManager::~RoomManager()
{
    RoomNode *current = head;

    while (current != nullptr)
    {
        RoomNode *temp = current;
        current = current->next;

        delete temp;
    }

    head = nullptr;
    tail = nullptr;
    count = 0;
}

bool RoomManager::addRoom()
{

    if (count >= maxRooms)
        return false;

    Room newRoom;

    newRoom.roomID = nextRoomID;
    newRoom.roomNumber = "R-" + std::to_string(nextRoomID);
    newRoom.patientID = -1;
    newRoom.status = AVAILABLE;

    RoomNode *newNode = new RoomNode(newRoom);

    if (head == nullptr)
    {

        head = newNode;
        tail = newNode;
    }
    else
    {

        tail->next = newNode;
        tail = newNode;
    }

    count++;
    nextRoomID++;

    return true;
}

bool RoomManager::assignRoom(
    int roomID,
    int patientID,
    const PatientManager &patientManager)
{
    if (patientID <= 0 || patientManager.findPatientInfo(patientID) == nullptr)
        return false;

    RoomNode *selectedRoom = nullptr;
    for (RoomNode *current = head; current != nullptr; current = current->next)
    {
        if (current->data.patientID == patientID)
            return false;
        if (current->data.roomID == roomID)
            selectedRoom = current;
    }

    if (selectedRoom == nullptr || selectedRoom->data.status == OCCUPIED)
        return false;

    selectedRoom->data.patientID = patientID;
    selectedRoom->data.status = OCCUPIED;
    return true;
}

bool RoomManager::removeRoom(int roomID)
{
    if (head == nullptr)
        return false;

    RoomNode *current = head;
    RoomNode *prev = nullptr;

    while (current != nullptr)
    {
        if (current->data.roomID == roomID)
        {
            if (current->data.status == OCCUPIED)
                return false;

            if (current == head)
            {
                head = head->next;
                if (head == nullptr)
                    tail = nullptr;
            }
            else
            {
                prev->next = current->next;
                if (current == tail)
                    tail = prev;
            }

            delete current;
            count--;
            return true;
        }

        prev = current;
        current = current->next;
    }

    return false;
}

Room *RoomManager::getRoomAt(int index) const
{
    if (index < 0 || index >= count)
        return nullptr;

    RoomNode *current = head;
    for (int i = 0; i < index && current != nullptr; ++i)
    {
        current = current->next;
    }

    return current ? &(current->data) : nullptr;
}

Room *RoomManager::findRoom(int roomID) const
{
    RoomNode *current = head;
    while (current != nullptr)
    {
        if (current->data.roomID == roomID)
            return &(current->data);
        current = current->next;
    }
    return nullptr;
}

bool RoomManager::releaseRoom(int roomID)
{
    Room *room = findRoom(roomID);
    if (!room)
        return false;

    if (room->status == AVAILABLE)
        return false;

    room->patientID = -1;
    room->status = AVAILABLE;
    return true;
}

bool RoomManager::releasePatient(int patientID)
{
    if (patientID <= 0)
        return false;

    RoomNode *current = head;
    while (current != nullptr)
    {
        if (current->data.status == OCCUPIED && current->data.patientID == patientID)
        {
            current->data.patientID = -1;
            current->data.status = AVAILABLE;
            return true;
        }
        current = current->next;
    }
    return false;
}

int RoomManager::getAvailableCount() const
{
    int avail = 0;
    RoomNode *current = head;
    while (current != nullptr)
    {
        if (current->data.status == AVAILABLE)
            avail++;
        current = current->next;
    }
    return avail;
}

int RoomManager::getOccupiedCount() const
{
    int occ = 0;
    RoomNode *current = head;
    while (current != nullptr)
    {
        if (current->data.status == OCCUPIED)
            occ++;
        current = current->next;
    }
    return occ;
}

bool RoomManager::saveToFile(const std::string &filename) const
{
    std::ofstream out(filename);

    if (!out.is_open())
        return false;

    out << nextRoomID << "\n";

    RoomNode *current = head;

    while (current != nullptr)
    {
        const Room &r = current->data;

        out << r.roomID << "|"
            << r.roomNumber << "|"
            << r.patientID << "|"
            << r.status << "\n";

        current = current->next;
    }

    out.close();

    return !out.fail();
}

bool RoomManager::loadFromFile(const std::string &filename)
{
    std::ifstream in(filename);

    if (!in.is_open() || head != nullptr)
        return false;

    if (!(in >> nextRoomID) || nextRoomID <= 0)
        return false;

    std::string line;
    std::getline(in, line);

    while (std::getline(in, line))
    {
        if (line.empty())
            continue;

        std::stringstream ss(line);

        Room r;
        int status;
        char separator1, separator2;

        if (!(ss >> r.roomID >> separator1) ||
            separator1 != '|' ||
            !std::getline(ss, r.roomNumber, '|') ||
            !(ss >> r.patientID >> separator2 >> status) ||
            separator2 != '|')
        {
            return false;
        }

        if (status != AVAILABLE && status != OCCUPIED)
            return false;

        if (count >= maxRooms || r.roomID <= 0 ||
            findRoom(r.roomID) != nullptr)
        {
            return false;
        }

        r.status = static_cast<RoomStatus>(status);

        RoomNode *newNode = new RoomNode(r);

        if (head == nullptr)
        {
            head = newNode;
            tail = newNode;
        }
        else
        {
            tail->next = newNode;
            tail = newNode;
        }

        count++;

        if (r.roomID >= nextRoomID)
            nextRoomID = r.roomID + 1;
    }

    return in.eof() && !in.bad();
}