/**
 * Loader.c - Bootloader for EfiMemoryDriver and Windows
 */

#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/DevicePathLib.h>
#include <Protocol/LoadedImage.h>
#include <Protocol/SimpleFileSystem.h>
#include <Guid/FileInfo.h>

#define DRIVER_PATH             L"\\EFI\\Microsoft\\Boot\\EfiMemoryDriver.efi"
#define ORIGINAL_BOOTMGFW_PATH  L"\\EFI\\Microsoft\\Boot\\bootmgfw_orig.efi"

//
// Forward declarations
//
EFI_STATUS LoadAndStartImage(EFI_HANDLE ParentImageHandle, CHAR16 *FilePath, BOOLEAN Fatal);
EFI_STATUS LocateFile(EFI_HANDLE ImageHandle, CHAR16 *FileName, EFI_DEVICE_PATH_PROTOCOL **DevicePath);

/**
 * UefiMain - Entry point
 */
EFI_STATUS
EFIAPI
UefiMain(
    IN EFI_HANDLE        ImageHandle,
    IN EFI_SYSTEM_TABLE  *SystemTable
)
{
    EFI_STATUS Status;

    Print(L"\n");
    Print(L"========================================\n");
    Print(L"  Custom EFI Bootloader v1.0\n");
    Print(L"========================================\n\n");

    // 1. Load our Driver
    Print(L"[*] Loading EfiMemoryDriver...\n");
    Status = LoadAndStartImage(ImageHandle, DRIVER_PATH, FALSE);
    if (EFI_ERROR(Status)) {
        Print(L"[WARN] Failed to load driver: %r\n", Status);
        Print(L"       Continuing execution...\n");
    } else {
        Print(L"[OK] Driver loaded successfully\n");
    }

    gBS->Stall(1000000); // 1 sec pause

    // 2. Load Windows
    Print(L"[*] Loading Windows Bootloader...\n");
    Status = LoadAndStartImage(ImageHandle, ORIGINAL_BOOTMGFW_PATH, TRUE);

    // Should not reach here if successful
    Print(L"[FATAL] Failed to load Windows: %r\n", Status);
    Print(L"Press any key to reboot.\n");
    
    EFI_INPUT_KEY Key;
    SystemTable->ConIn->Reset(SystemTable->ConIn, FALSE);
    while (SystemTable->ConIn->ReadKeyStroke(SystemTable->ConIn, &Key) == EFI_NOT_READY);
    
    SystemTable->RuntimeServices->ResetSystem(EfiResetCold, EFI_SUCCESS, 0, NULL);
    
    return Status;
}

/**
 * LoadAndStartImage - Helper to load and start an EFI image
 */
EFI_STATUS
LoadAndStartImage(
    EFI_HANDLE ParentImageHandle,
    CHAR16     *FilePath,
    BOOLEAN    Fatal
)
{
    EFI_STATUS                Status;
    EFI_DEVICE_PATH_PROTOCOL  *DevicePath = NULL;
    EFI_HANDLE                ImageHandle = NULL;

    // Locate file
    Status = LocateFile(ParentImageHandle, FilePath, &DevicePath);
    if (EFI_ERROR(Status)) {
        Print(L"[ERROR] Cannot locate %s: %r\n", FilePath, Status);
        return Status;
    }

    // Load image
    Status = gBS->LoadImage(
        FALSE,
        ParentImageHandle,
        DevicePath,
        NULL,
        0,
        &ImageHandle
    );

    FreePool(DevicePath);

    if (EFI_ERROR(Status)) {
        Print(L"[ERROR] Cannot load image: %r\n", Status);
        return Status;
    }

    // Start image
    Status = gBS->StartImage(ImageHandle, NULL, NULL);
    
    // Check if it returned an error (for drivers, success usually means they stay resident)
    if (EFI_ERROR(Status)) {
        Print(L"[ERROR] StartImage returned: %r\n", Status);
    }
    
    return Status;
}

/**
 * LocateFile - Build device path for a file
 */
EFI_STATUS
LocateFile(
    EFI_HANDLE                ImageHandle,
    CHAR16                    *FileName,
    EFI_DEVICE_PATH_PROTOCOL  **DevicePath
)
{
    EFI_STATUS                       Status;
    EFI_LOADED_IMAGE_PROTOCOL        *LoadedImage;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL  *FileSystem;
    EFI_FILE_PROTOCOL                *Root;
    EFI_FILE_PROTOCOL                *File;
    EFI_DEVICE_PATH_PROTOCOL         *DevPath;
    
    // Get LoadedImage protocol to find our device
    Status = gBS->HandleProtocol(
        ImageHandle,
        &gEfiLoadedImageProtocolGuid,
        (VOID **)&LoadedImage
    );
    if (EFI_ERROR(Status)) {
        return Status;
    }
    
    // Get FileSystem protocol
    Status = gBS->HandleProtocol(
        LoadedImage->DeviceHandle,
        &gEfiSimpleFileSystemProtocolGuid,
        (VOID **)&FileSystem
    );
    if (EFI_ERROR(Status)) {
        return Status;
    }
    
    // Open root
    Status = FileSystem->OpenVolume(FileSystem, &Root);
    if (EFI_ERROR(Status)) {
        return Status;
    }
    
    // Check if file exists
    Status = Root->Open(Root, &File, FileName, EFI_FILE_MODE_READ, 0);
    if (EFI_ERROR(Status)) {
        Root->Close(Root);
        return Status;
    }
    
    File->Close(File);
    Root->Close(Root);
    
    // Build Device Path
    DevPath = FileDevicePath(LoadedImage->DeviceHandle, FileName);
    if (DevPath == NULL) {
        return EFI_OUT_OF_RESOURCES;
    }
    
    *DevicePath = DevPath;
    return EFI_SUCCESS;
}
