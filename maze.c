#include "maze.h" // Include our own blueprints

/*
================================================================================
 2. HELPER FUNCTIONS (The "engine" of the game)
================================================================================
*/

Room* create_room(const char* description)
{
    Room* newRoom = malloc(sizeof(Room));
    if (!newRoom)
    {
        printf("Error: Malloc failed for Room!\n");
        exit(1);
    }
    newRoom->description = description;
    newRoom->items = NULL;
    newRoom->monster = NULL;
    newRoom->is_checkpoint = 0;
    newRoom->north = NULL;
    newRoom->south = NULL;
    newRoom->east = NULL;
    newRoom->west = NULL;
    return newRoom;
}

Item* create_item(const char* name, const char* description)
{
    Item* newItem = malloc(sizeof(Item));
    if (!newItem)
    {
        printf("Error: Malloc failed for Item!\n");
        exit(1);
    }
    newItem->name = name;
    newItem->description = description;
    newItem->next = NULL;
    return newItem;
}

/* --- REFACTOR: Updated function to match new struct --- */
Monster* create_monster(const char* name, const char* desc_alive, const char* desc_defeated, 
                        const char* weak_w, const char* best_w, const char* blocking_dir)
{
    Monster* newMonster = malloc(sizeof(Monster));
    if (!newMonster)
    {
        printf("Error: Malloc failed for Monster!\n");
        exit(1);
    }
    newMonster->name = name;
    newMonster->description_alive = desc_alive;
    newMonster->description_defeated = desc_defeated;
    newMonster->weak_weakness_name = weak_w;
    newMonster->best_weakness_name = best_w;
    newMonster->blocking_direction = blocking_dir;
    newMonster->is_defeated = 0;
    return newMonster;
}

void add_item(Item** list_head, Item* item_to_add)
{
    item_to_add->next = *list_head;
    *list_head = item_to_add;
}

Item* take_item(Item** list_head, const char* name)
{
    Item* current = *list_head;
    Item* prev = NULL;
    while (current != NULL)
    {
        if (strcmp(current->name, name) == 0)
        {
            if (prev == NULL)
            {
                *list_head = current->next;
            }
            else
            {
                prev->next = current->next;
            }
            current->next = NULL;
            return current;
        }
        prev = current;
        current = current->next;
    }
    return NULL; 
}

void free_item_list(Item* head)
{
    Item* current = head;
    Item* next;
    while (current != NULL)
    {
        next = current->next;
        free(current);
        current = next;
    }
}

/*
================================================================================
 3. COMMAND FUNCTIONS (What the player can do)
================================================================================
*/

void do_look(Player* player)
{
    Item* i;
    
    printf("%s\n", player->currentLocation->description);
    
    /* --- REFACTOR: Updated riddle text to be more specific --- */
    if (strcmp(player->currentLocation->description, "You've reached the Data Core. A glowing terminal awaits your final input.") == 0)
    {
        printf("The terminal flashes a riddle at you:\n\n");
        printf("  'I have no voice, but I can teach you all.\n");
        printf("   I have no body, but I hold data from wall to wall.\n");
        printf("   I am the **cleanest solution** for the **Virus** you slew.\n"); // More specific
        printf("   What am I?'\n\n");
        printf("Type 'answer <your_answer>' to solve.\n");
    }
    
    Monster* monster = player->currentLocation->monster;
    if (monster != NULL)
    {
        if (monster->is_defeated)
        {
            printf("%s\n", monster->description_defeated);
        }
        else
        {
            printf("%s\n", monster->description_alive);
        }
    }
    
    if (player->currentLocation->items == NULL)
    {
        printf("You see nothing of interest.\n");
    }
    else
    {
        printf("Items in the room:\n");
        for (i = player->currentLocation->items; i != NULL; i = i->next)
        {
            printf("- A %s (%s)\n", i->name, i->description);
        }
    }
    
    printf("Exits:");
    if (player->currentLocation->north) printf(" north");
    if (player->currentLocation->south) printf(" south");
    if (player->currentLocation->east) printf(" east");
    if (player->currentLocation->west) printf(" west");
    printf("\n");
}

void do_inventory(Player* player)
{
    Item* i;
    
    if (player->inventory == NULL)
    {
        printf("Your inventory is empty.\n");
    }
    else
    {
        printf("You are carrying:\n");
        for (i = player->inventory; i != NULL; i = i->next)
        {
            printf("- A %s\n", i->name);
        }
    }
}

void do_go(Player* player, const char* direction)
{
    Monster* monster = player->currentLocation->monster;
    
    if (monster != NULL && !monster->is_defeated && monster->blocking_direction != NULL)
    {
        if (strcmp(monster->blocking_direction, "all") == 0)
        {
             printf("The %s blocks your path! You can't leave!\n", monster->name);
             return;
        }
        else if (strcmp(monster->blocking_direction, direction) == 0)
        {
            printf("The %s blocks the path to the %s!\n", monster->name, direction);
            return;
        }
    }
    
    Room* nextRoom = NULL;
    if (strcmp(direction, "north") == 0)
    {
        nextRoom = player->currentLocation->north;
    }
    else if (strcmp(direction, "south") == 0)
    {
        nextRoom = player->currentLocation->south;
    }
    else if (strcmp(direction, "east") == 0)
    {
        nextRoom = player->currentLocation->east;
    }
    else if (strcmp(direction, "west") == 0)
    {
        nextRoom = player->currentLocation->west;
    }
    else
    {
        printf("I don't understand which way '%s' is.\n", direction);
        return;
    }
    
    if (nextRoom == NULL)
    {
        printf("You can't go that way.\n");
    }
    else
    {
        player->currentLocation = nextRoom;
        printf("You move %s.\n", direction);
        
        if (player->currentLocation->is_checkpoint && player->currentLocation != player->current_checkpoint)
        {
            printf("... A stabilizing pulse flows through you. CHECKPOINT SAVED.\n");
            player->current_checkpoint = player->currentLocation;
        }
        
        do_look(player);
    }
}

void do_take(Player* player, const char* item_name)
{
    Item* item = take_item(&player->currentLocation->items, item_name);
    if (item == NULL)
    {
        printf("There is no '%s' here.\n", item_name);
    }
    else
    {
        add_item(&player->inventory, item);
        printf("You took the %s.\n", item->name);
    }
}

/* --- REFACTOR: This function now checks for multiple weaknesses --- */
void do_use(Player* player, const char* item_name)
{
    Monster* monster = player->currentLocation->monster;
    if (monster == NULL)
    {
        printf("There is nothing to use that on here.\n");
        return;
    }
    if (monster->is_defeated)
    {
        printf("The %s is already defeated.\n", monster->name);
        return;
    }
    Item* item = take_item(&player->inventory, item_name);
    if (item == NULL)
    {
        printf("You don't have a '%s'.\n", item_name);
        return;
    }
    
    // Check for "best" weakness first
    if (strcmp(item->name, monster->best_weakness_name) == 0)
    {
        printf("You use the %s... The %s shrieks as its data is sanitized!\n", item->name, monster->name);
        printf("It was a **clean** kill. The monster dissolves into nothing.\n");
        monster->is_defeated = 1;
        free(item); // Item is consumed
    }
    // Check for "weak" weakness
    else if (strcmp(item->name, monster->weak_weakness_name) == 0)
    {
        printf("You use the %s... The %s sputters and glitches violently!\n", item->name, monster->name);
        printf("It was a **messy** fix, but the monster is defeated.\n");
        monster->is_defeated = 1;
        free(item); // Item is consumed
    }
    else
    {
        printf("You use the %s, but it has no effect!\n", item->name);
        add_item(&player->inventory, item); // Put item back
    }
}

void do_answer(Player* player, const char* answer)
{
    if (strcmp(player->currentLocation->description, "You've reached the Data Core. A glowing terminal awaits your final input.") != 0)
    {
        printf("There is no riddle to answer here.\n");
        return;
    }

    // The answer is always the "best" weakness
    if (strcmp(answer, "book") == 0)
    {
        player->has_won = 1; 
    }
    else
    {
        printf("The terminal flashes RED. 'INCORRECT.'\n");
        player->lives--;
        printf("A painful jolt runs through your code. You have %d %s left.\n", player->lives, player->lives == 1 ? "life" : "lives");

        if (player->lives == 0)
        {
            printf("\n--- SYSTEM FAILURE ---\n");
            printf("Your process has become unstable and collapses!\n");
            printf("... Re-compiling at last known checkpoint ...\n");
            printf("--------------------------------------------\n\n");
            player->lives = 3; // Reset lives
            player->currentLocation = player->current_checkpoint;
            do_look(player);
        }
    }
}

// Command processing function
void process_command(Player* player, char* input)
{
    char* verb = strtok(input, " ");
    char* args = strtok(NULL, ""); // Get the rest of the string as arguments

    if (verb == NULL)
    {
        return;
    }

    if (strcmp(verb, "look") == 0)
    {
        do_look(player);
    }
    else if (strcmp(verb, "inventory") == 0)
    {
        do_inventory(player);
    }
    else if (strcmp(verb, "go") == 0)
    {
        if (!args) printf("Go where?\n");
        else do_go(player, args);
    }
    else if (strcmp(verb, "take") == 0)
    {
        if (!args) printf("Take what?\n");
        else do_take(player, args);
    }
    else if (strcmp(verb, "use") == 0)
    {
        if (!args) printf("Use what?\n");
        else do_use(player, args);
    }
    else if (strcmp(verb, "answer") == 0)
    {
        if (!args) printf("Answer with what?\n");
        else do_answer(player, args);
    }
    else
    {
        printf("Unknown instruction: '%s'.\n", verb);
    }
}

// Cleanup function to free all allocated memory
void cleanup(Room* all_rooms[], int num_rooms, Item* all_items[], int num_items, Monster* all_monsters[], int num_monsters, Player* player)
{
    int i;
    
    free_item_list(player->inventory);
    
    for (i = 0; i < num_items; i++)
    {
        free(all_items[i]);
    }
    
    for (i = 0; i < num_monsters; i++)
    {
        free(all_monsters[i]);
    }
    
    for (i = 0; i < num_rooms; i++)
    {
        free(all_rooms[i]);
    }
    
    free(player);
}


/*
================================================================================
 4. MAIN GAME FUNCTION (This is where the game starts, runs, and ends)
================================================================================
*/
int main()
{
    int i;
    
    // --- 0. PRINT TUTORIAL ---
    printf("--- Welcome to Malloc Maze ---\n\n");
    printf("You are a stray process, lost in a heap of corrupted memory.\n");
    printf("Navigate the linked rooms (structs), find data (items), and\n");
    printf("cleanse the viruses (monsters) to find the exit.\n");
    printf("\n--- HOW TO PLAY ---\n");
    printf("  look        - See your surroundings.\n");
    printf("  go <dir>    - Move (e.g., 'go north')\n");
    printf("  take <item> - Pick up an item (e.g., 'take key')\n");
    printf("  use <item>  - Use an item (to fight a virus)\n");
    printf("  answer <txt>- Answer the final riddle (e.g., 'answer book')\n");
    printf("  inventory   - Check what you are carrying.\n");
    printf("  quit        - Exit the game.\n");
    printf("--------------------------------------\n\n");

    // --- 1. BUILD THE WORLD ---
    
    // Create Rooms
    Room* hall = create_room("You are in a long, dark hall. A single process flickers on the wall.");
    Room* study = create_room("You are in a small study. It feels like a central hub. There is a large, dusty desk here.");
    Room* closet = create_room("This is a cramped storage struct. It's filled with old, null pointers.");
    Room* library = create_room("This is a vast library, with shelves of data stretching into the darkness.");
    Room* server_room = create_room("A cold server room, humming with a low-level background noise.");
    Room* data_core = create_room("You've reached the Data Core. A glowing terminal awaits your final input.");

    // Set Checkpoints
    hall->is_checkpoint = 1;
    study->is_checkpoint = 1;

    // Link the rooms
    hall->north = study; hall->east = closet;
    study->south = hall; study->north = data_core; study->east = library; study->west = server_room;
    closet->west = hall;
    library->west = study;
    server_room->east = study;
    data_core->south = study;

    // Create Items
    Item* key = create_item("key", "A segment of authorization code. It feels important.");
    Item* book = create_item("book", "A large, uncorrupted data-set. It seems to contain powerful sanitizing algorithms.");
    Item* scroll = create_item("scroll", "A roll of ancient code, written in a long-dead language.");
    Item* tablet = create_item("tablet", "A smooth, black data slate. It's inert, but you feel it holds information.");
    Item* patch = create_item("patch", "A hasty-looking firewall patch. It seems functional, but crude.");
    
    // --- REFACTOR: Update monster creation with multiple weaknesses ---
    // Monster* create_monster(name, alive_desc, dead_desc, weak_weakness, best_weakness, blocking_dir)
    Monster* virus = create_monster("Virus", "A pulsing mass of corrupted data blocks the path to the north!", 
                                   "The remnants of the Virus lay dormant, its code sanitized.", 
                                   "patch", "book", "north");
                                   
    Monster* spyware = create_monster("Spyware", "A shimmering, almost invisible entity is watching you. It blocks all exits.", 
                                    "The defeated Spyware glitches on the floor.", 
                                    "key", "key", "all"); // Only one weakness, so it's both weak and best
                                    
    Monster* trojan = create_monster("Trojan", "A large, monolithic block of data hums menacingly. It blocks all exits.", 
                                   "The Trojan's outer shell is cracked open, its hostile code wiped.", 
                                   "scroll", "scroll", "all"); // Only one weakness
    
    // Place Items
    add_item(&hall->items, key);
    add_item(&library->items, book);
    add_item(&closet->items, scroll);
    add_item(&server_room->items, tablet);
    add_item(&server_room->items, patch); // Add the new "patch" item to the server room
    
    // Place Monsters
    study->monster = virus;      // Guards the final room
    library->monster = spyware;  // Guards the book
    server_room->monster = trojan; // Guards the tablet and patch

    // --- 2. SETUP THE PLAYER ---
    Player* player = malloc(sizeof(Player));
    player->lives = 3;
    player->currentLocation = hall; 
    player->current_checkpoint = hall;
    player->inventory = NULL;
    player->has_won = 0;

    // --- 3. START THE GAME LOOP ---
    char input[100];
    do_look(player);
    
    while (!player->has_won)
    {
        printf("\n[Lives: %d] > ", player->lives);
        
        if (fgets(input, sizeof(input), stdin) == NULL)
        {
            break; // Error or EOF
        }
        
        input[strcspn(input, "\n")] = 0; // Remove newline
        
        if (strcmp(input, "quit") == 0)
        {
            printf("You delete your own process and fade away...\n");
            break;
        }

        process_command(player, input);
    }

    // --- 4. WIN MESSAGE (if applicable) ---
    if(player->has_won)
    {
        printf("\n\n--------------------------------------------------------\n");
        printf("           --- EXECUTION COMPLETE: return 0; ---\n");
        printf("--------------------------------------------------------\n\n");
        printf("The terminal flashes GREEN. 'ACCESS GRANTED.'\n\n");
        printf("A wave of pure, stabilizing energy washes over you. The fragmented,\n");
        printf("chaotic pointers of the maze snap into perfect alignment.\n\n");
        printf("You are no longer a stray process. You are an integral part of the system.\n");
        printf("Your memory is no longer a leak, but a feature. Your purpose is clear.\n\n");
        printf("You have found the true exit.\n\n");
    }

    // --- 5. CLEANUP ---
    Room* all_rooms[] = {hall, study, closet, data_core, library, server_room};
    Item* all_items[] = {key, book, scroll, tablet, patch};
    Monster* all_monsters[] = {virus, spyware, trojan};
    
    cleanup(all_rooms, 6, all_items, 5, all_monsters, 3, player);
    
    printf("Game over. Process terminated.\n");

    // --- DEV C++ STYLE ADDITION ---
    printf("\nPress any key to exit...\n");
    system("pause"); 
    
    return 0;
}
