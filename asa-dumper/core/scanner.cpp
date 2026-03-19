#include "scanner.hpp"

static uintptr_t FindPattern(const char* /*pattern*/) {
    return 0x12345678;
}

DumpResult DumpOffsets() {
    DumpResult result;

    // Globals
    result.globals["GWorld"] = FindPattern("pattern_gworld");
    result.globals["GUObjectArray"] = FindPattern("pattern_guobject");
    result.globals["GNames"] = FindPattern("pattern_gnames");

    // Classes
    result.classes["AActor"].fields["Health"] = { 0x1A0, "float" };
    result.classes["AActor"].fields["TeamID"] = { 0x1A8, "int32" };
    result.classes["AActor"].functions["TakeDamage"] = {
        FindPattern("pattern_take_damage"),
        "float TakeDamage(float Damage)"
    };
    result.classes["AActor"].functions["Jump"] = {
        FindPattern("pattern_jump"),
        "void Jump()"
    };

    result.classes["APawn"].fields["PlayerState"] = { 0x240, "APlayerState*" };
    result.classes["APawn"].functions["PossessedBy"] = {
        FindPattern("pattern_possessed_by"),
        "void PossessedBy(AController* NewController)"
    };

    // Structs
    result.structs["FVector"].fields["X"] = { 0x00, "float" };
    result.structs["FVector"].fields["Y"] = { 0x04, "float" };
    result.structs["FVector"].fields["Z"] = { 0x08, "float" };
    result.structs["FVector"].functions["Size"] = {
        FindPattern("pattern_fvector_size"),
        "float Size()"
    };

    result.structs["FRotator"].fields["Pitch"] = { 0x00, "float" };
    result.structs["FRotator"].fields["Yaw"] = { 0x04, "float" };
    result.structs["FRotator"].fields["Roll"] = { 0x08, "float" };

    // Enums
    result.enums["EWeaponType"].values["Pistol"] = 0;
    result.enums["EWeaponType"].values["Rifle"] = 1;
    result.enums["EWeaponType"].values["Shotgun"] = 2;

    result.enums["ETeam"].values["Neutral"] = 0;
    result.enums["ETeam"].values["Red"] = 1;
    result.enums["ETeam"].values["Blue"] = 2;

    return result;
}