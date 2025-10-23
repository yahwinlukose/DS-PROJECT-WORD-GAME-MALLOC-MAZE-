#ifndef MAZE_H
#define MAZE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
================================================================================
 1. BLUEPRINTS (The Data Structures)
================================================================================
*/

typedef struct Item
{
    const char* name;
    const char* description;
    struct Item* next;
} Item;

typedef struct Monster
{
    const char* name;
    const char* description_alive;
    const char* description_defeated;
    
    /* --- REFACTOR ---
     * Replaced 'weakness_item_name' with two fields.
     * This allows multiple items to defeat the monster.
     * The 'best_weakness_name' is the one the riddle will ask about.
    */
    const char* weak_weakness_name; 
    const char* best_weakness_name; 
    
    int is_defeated;
    const char* blocking_direction;
} Monster;

typedef struct Room
{
    const char* description;
    Item* items;
    Monster* monster;
    int is_checkpoint;
    
    struct Room* north;
    struct Room* south;
    struct Room* east;
    struct Room* west;
} Room;

typedef struct Player
{
    Room* currentLocation;
    Item* inventory;
    int lives;
    Room* current_checkpoint;
    int has_won;
} Player;

/*
================================================================================
 2. FUNCTION PROTOTYPES (The "Table of Contents")
================================================================================
*/

// Helper Functions
Room* create_room(const char* description);
Item* create_item(const char* name, const char* description);
/* --- REFACTOR: Updated monster prototype --- */
Monster* create_monster(const char* name, const char* desc_alive, const char* desc_defeated, 
                        const char* weak_w, const char* best_w, const char* blocking_dir);
void add_item(Item** list_head, Item* item_to_add);
Item* take_item(Item** list_head, const char* name);
void free_item_list(Item* head);

// Command Functions
void do_look(Player* player);
void do_inventory(Player* player);
void do_go(Player* player, const char* direction);
void do_take(Player* player, const char* item_name);
void do_use(Player* player, const char* item_name);
void do_answer(Player* player, const char* answer);

// Engine Functions
void process_command(Player* player, char* input);
void cleanup(Room* all_rooms[], int num_rooms, Item* all_items[], int num_items, Monster* all_monsters[], int num_monsters, Player* player);

#endif // MAZE_H
