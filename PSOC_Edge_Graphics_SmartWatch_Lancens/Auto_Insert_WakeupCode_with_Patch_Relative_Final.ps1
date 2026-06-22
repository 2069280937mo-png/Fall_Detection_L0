<#
Function: Automatically detect hardware version macro value, intelligently insert hibernation wake-up code
Macro Definition: ENABLE_20260113_BUTTON_HARDWARE (1 = New hardware version -> Low level wake | 0 = Old hardware version -> High level wake)
Core Features: Relative path (run from root), eliminate infinite loops, no splicing errors, no duplicate overlays, automatic indent alignment, automatic backup, zero configuration
Usage: Enter .\Auto_Insert_WakeupCode.ps1 in PowerShell and press Enter
#>
# ======================== Project Files [Relative Path] - No modification needed - Run script from root directory ========================
$main_h_Path = ".\proj_cm55\include\main.h"
$cycfg_system_c_Path = ".\bsps\TARGET_APP_KIT_PSE84_EVAL_EPC2\config\GeneratedSource\cycfg_system.c"
$macroName = "ENABLE_20260113_BUTTON_HARDWARE"
$targetCodeLine = "Cy_SysPm_DeepSleepUpdate();"
$wakeupCodeKeyword = "Cy_SysPm_SetHibernateWakeupSource("

# ======================== Step 1: Read hardware version macro value from main.h ========================
Write-Host "`n==================== Script Start Execution ====================" -ForegroundColor Green
if(-not (Test-Path -Path $main_h_Path)){
    Write-Host "[ERROR] File not found: $main_h_Path" -ForegroundColor Red
    Write-Host "[CHECK] Please confirm the script is in the PSOC_Edge_Graphics_SmartWatch_Lancens root directory!" -ForegroundColor Red
    exit 1
}

# Precisely match macro definition #define ENABLE_20260113_BUTTON_HARDWARE 0/1
$macroMatchResult = Select-String -Path $main_h_Path -Pattern "^#define\s+$macroName\s+(\d+)" -CaseSensitive
if(-not $macroMatchResult){
    Write-Host "[WARNING] Macro definition not found in main.h: #define $macroName 0 or 1" -ForegroundColor Yellow
    $hardwareVersionValue = 0
    Write-Host "Default value assigned: Hardware Version = $hardwareVersionValue (Old hardware)" -ForegroundColor Cyan
}else{
    $hardwareVersionValue = [int]$macroMatchResult.Matches.Groups[1].Value
    Write-Host "[SUCCESS] Successfully read macro definition value: $macroName = $hardwareVersionValue" -ForegroundColor Green
}

# ======================== Step 2: Determine the wake-up code to insert based on hardware version ========================
if($hardwareVersionValue -eq 1){
    $codeToInsert = "Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_LOW);"
    Write-Host "[INFO] Current hardware version: New version -> Insert [Low Level Wake-up] code" -ForegroundColor Green
}else{
    $codeToInsert = "Cy_SysPm_SetHibernateWakeupSource(CY_SYSPM_HIBERNATE_PIN1_HIGH);"
    Write-Host "[INFO] Current hardware version: Old version -> Insert [High Level Wake-up] code" -ForegroundColor Green
}
Write-Host "[INFO] Code to insert: $codeToInsert" -ForegroundColor Green

# ======================== Step 3: Backup original file + Read target file content ========================
if(-not (Test-Path -Path $cycfg_system_c_Path)){
    Write-Host "[ERROR] File not found: $cycfg_system_c_Path" -ForegroundColor Red
    Write-Host "[CHECK] Please confirm the script is in the PSOC_Edge_Graphics_SmartWatch_Lancens root directory!" -ForegroundColor Red
    exit 1
}

# Automatically backup original file, backup file with timestamp, prevent errors and enable one-click recovery
$backupFilePath = $cycfg_system_c_Path + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
Copy-Item -Path $cycfg_system_c_Path -Destination $backupFilePath -Force
Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Green

# Read all content of the file
$fileAllLines = Get-Content -Path $cycfg_system_c_Path -Encoding UTF8
$newFileContent = @()
$isInsertPerformed = $false

# ======================== Step 4: Core Logic [Two-step decoupling Absolutely stable Never loop] ========================
# ===== Step 1: Global cleanup -> Filter out all old wake-up codes in the file, get clean content, no residue =====
Write-Host "[INFO] Starting cleanup: Deleting all old wake-up codes in the file" -ForegroundColor Green
foreach($lineContent in $fileAllLines)
{
    # Only keep lines that are not wake-up code -> Thoroughly clean all old codes, one step at a time
    if(-not $lineContent.Trim().StartsWith($wakeupCodeKeyword))
    {
        $newFileContent += $lineContent
    }
}

# ===== Step 2: Precise insertion -> Traverse clean content, find target line, insert new code above [All version compatible syntax] =====
$finalFileContent = @()
foreach($lineContent in $newFileContent)
{
    $trimmedLine = $lineContent.Trim()
    if($trimmedLine -eq $targetCodeLine)
    {
        # ===== Compatible with all PS versions: Standard if-else judgment indentation, no syntax errors =====
        $indentSpace = ""
        $indentMatch = [regex]::Match($lineContent, "^(\s+)")
        if($indentMatch.Success)
        {
            $indentSpace = $indentMatch.Groups[1].Value
        }
        $finalCodeToInsert = $indentSpace + $codeToInsert
        
        # Insert wake-up code first, then insert target code, no splicing errors, indentation perfectly aligned
        $finalFileContent += $finalCodeToInsert
        $finalFileContent += $lineContent
        Write-Host "[INFO] Insertion successful: Added [$finalCodeToInsert] above target line" -ForegroundColor Green
        $isInsertPerformed = $true
    }
    else
    {
        $finalFileContent += $lineContent
    }
}

# ======================== Step 5: Write modified content to file ========================
if(-not $isInsertPerformed){
    Write-Host "[WARNING] Target code line not found in file: $targetCodeLine" -ForegroundColor Yellow
    $finalFileContent = $fileAllLines
}
# Write file, preserve original encoding UTF8, don't break format, don't error
$finalFileContent | Set-Content -Path $cycfg_system_c_Path -Encoding UTF8 -Force

# ======================== Step 6: Execution result summary ========================
Write-Host "`n==================== Script Execution Completed ====================" -ForegroundColor Green
if($isInsertPerformed){
    Write-Host "[INFO] Execution result: Hardware configuration update successful! File contains only 1 wake-up code line, no duplicates/no overlays" -ForegroundColor Green
}else{
    Write-Host "[INFO] Execution result: No update needed, file content unchanged" -ForegroundColor Green
}
Write-Host "`n[INFO] Script finished, safe to compile project!`n" -ForegroundColor Cyan

# ======================== Add files from mtb_shared_patches ========================
Write-Host "`n==================== Start processing files in mtb_shared_patches ====================" -ForegroundColor Green

# Calculate the correct target directory path using relative paths
$sourceDir = ".\mtb_shared_patches\display-amoled-co5300"
$targetDir = "..\mtb_shared\display-amoled-co5300\release-v1.0.0"

if(Test-Path -Path $sourceDir){
    $patchFiles = Get-ChildItem -Path $sourceDir -File
    if($patchFiles.Count -gt 0){
        foreach($file in $patchFiles){
            $sourceFilePath = Join-Path -Path $sourceDir -ChildPath $file.Name
            $targetFilePath = Join-Path -Path $targetDir -ChildPath $file.Name
            
            if(Test-Path -Path $targetFilePath){
                # Backup original file
                $backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
                Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
                Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Yellow
                
                # Copy file
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] Successfully copied $($file.Name) to $targetFilePath" -ForegroundColor Green
            }else{
                # 新增文件直接复制
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] New file added: $($file.Name) to $targetFilePath" -ForegroundColor Green
            }
        }
        Write-Host "[INFO] All patch operations completed" -ForegroundColor Green
    }else{
        Write-Host "[INFO] No files in mtb_shared_patches directory" -ForegroundColor Yellow
    }
}else{
    Write-Host "[ERROR] Directory not found: $sourceDir" -ForegroundColor Red
}

Write-Host "`n==================== mtb_shared patch completed ====================" -ForegroundColor Green

# ======================== Add files from mtb_shared_patches ========================
Write-Host "`n==================== Start processing files in mtb_shared_patches ====================" -ForegroundColor Green

# Calculate the correct target directory path using relative paths
$sourceDir = ".\mtb_shared_patches\wifi-host-driver"
$targetDir = "..\mtb_shared\wifi-host-driver\latest-v5.X\WHD\COMPONENT_WIFI6\src"

if(Test-Path -Path $sourceDir){
    $patchFiles = Get-ChildItem -Path $sourceDir -File
    if($patchFiles.Count -gt 0){
        foreach($file in $patchFiles){
            $sourceFilePath = Join-Path -Path $sourceDir -ChildPath $file.Name
            $targetFilePath = Join-Path -Path $targetDir -ChildPath $file.Name
            
            if(Test-Path -Path $targetFilePath){
                # Backup original file
                $backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
                Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
                Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Yellow
                
                # Copy file
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] Successfully copied $($file.Name) to $targetFilePath" -ForegroundColor Green
            }else{
                # 新增文件直接复制
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] New file added: $($file.Name) to $targetFilePath" -ForegroundColor Green
            }
        }
        Write-Host "[INFO] All patch operations completed" -ForegroundColor Green
    }else{
        Write-Host "[INFO] No files in mtb_shared_patches directory" -ForegroundColor Yellow
    }
}else{
    Write-Host "[ERROR] Directory not found: $sourceDir" -ForegroundColor Red
}

Write-Host "`n==================== mtb_shared patch completed ====================" -ForegroundColor Green

# ======================== Add files from mtb_shared_patches ========================
Write-Host "`n==================== Start processing files in mtb_shared_patches ====================" -ForegroundColor Green

# Calculate the correct target directory path using relative paths
$sourceDir = ".\mtb_shared_patches\ota-update"
$targetDir = "..\mtb_shared\ota-update\release-v4.5.1\source"
if(Test-Path -Path $sourceDir){
    $patchFiles = Get-ChildItem -Path $sourceDir -File
    if($patchFiles.Count -gt 0){
        foreach($file in $patchFiles){
            $sourceFilePath = Join-Path -Path $sourceDir -ChildPath $file.Name
            $targetFilePath = Join-Path -Path $targetDir -ChildPath $file.Name
            
            if(Test-Path -Path $targetFilePath){
                # Backup original file
                $backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
                Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
                Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Yellow
                
                # Copy file
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] Successfully copied $($file.Name) to $targetFilePath" -ForegroundColor Green
            }else{
                # 新增文件直接复制
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] New file added: $($file.Name) to $targetFilePath" -ForegroundColor Green
            }
        }
        Write-Host "[INFO] All patch operations completed" -ForegroundColor Green
    }else{
        Write-Host "[INFO] No files in mtb_shared_patches directory" -ForegroundColor Yellow
    }
}else{
    Write-Host "[ERROR] Directory not found: $sourceDir" -ForegroundColor Red
}

Write-Host "`n==================== mtb_shared patch completed ====================" -ForegroundColor Green

# ======================== Add files from mtb_shared_patches ========================
Write-Host "`n==================== Start processing files in mtb_shared_patches ====================" -ForegroundColor Green

# Calculate the correct target directory path using relative paths
$sourceDir = ".\mtb_shared_patches\btstack-integration"
$targetDir = "..\mtb_shared\btstack-integration\latest-v7.X\COMPONENT_HCI-UART\platform_hal_wrappers"
if(Test-Path -Path $sourceDir){
    $patchFiles = Get-ChildItem -Path $sourceDir -File
    if($patchFiles.Count -gt 0){
        foreach($file in $patchFiles){
            $sourceFilePath = Join-Path -Path $sourceDir -ChildPath $file.Name
            $targetFilePath = Join-Path -Path $targetDir -ChildPath $file.Name
            
            if(Test-Path -Path $targetFilePath){
                # Backup original file
                $backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
                Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
                Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Yellow
                
                # Copy file
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] Successfully copied $($file.Name) to $targetFilePath" -ForegroundColor Green
            }else{
                # 新增文件直接复制
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] New file added: $($file.Name) to $targetFilePath" -ForegroundColor Green
            }
        }
        Write-Host "[INFO] All patch operations completed" -ForegroundColor Green
    }else{
        Write-Host "[INFO] No files in mtb_shared_patches directory" -ForegroundColor Yellow
    }
}else{
    Write-Host "[ERROR] Directory not found: $sourceDir" -ForegroundColor Red
}

Write-Host "`n==================== mtb_shared patch completed ====================" -ForegroundColor Green

# ======================== Add files from mtb_shared_patches ========================
Write-Host "`n==================== Start processing files in mtb_shared_patches ====================" -ForegroundColor Green

# Calculate the correct target directory path using relative paths
$sourceDir = ".\mtb_shared_patches\wifi-resources"
$targetDir = "..\mtb_shared\wifi-resources\release-v3.0.0\nvram\COMPONENT_WIFI6\COMPONENT_55500\COMPONENT_CYW55513_MOD_PSE84_SOM"

if(Test-Path -Path $sourceDir){
    $patchFiles = Get-ChildItem -Path $sourceDir -File
    if($patchFiles.Count -gt 0){
        foreach($file in $patchFiles){
            $sourceFilePath = Join-Path -Path $sourceDir -ChildPath $file.Name
            $targetFilePath = Join-Path -Path $targetDir -ChildPath $file.Name
            
            if(Test-Path -Path $targetFilePath){
                # Backup original file
                $backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
                Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
                Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Yellow
                
                # Copy file
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] Successfully copied $($file.Name) to $targetFilePath" -ForegroundColor Green
            }else{
                # 新增文件直接复制
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] New file added: $($file.Name) to $targetFilePath" -ForegroundColor Green
            }
        }
        Write-Host "[INFO] All patch operations completed" -ForegroundColor Green
    }else{
        Write-Host "[INFO] No files in mtb_shared_patches directory" -ForegroundColor Yellow
    }
}else{
    Write-Host "[ERROR] Directory not found: $sourceDir" -ForegroundColor Red
}

Write-Host "`n==================== mtb_shared patch completed ====================" -ForegroundColor Green
# ======================== Add files from mtb_shared_patches ========================
Write-Host "`n==================== Start processing files in mtb_shared_patches ====================" -ForegroundColor Green

# Calculate the correct target directory path using relative paths
$sourceDir = ".\mtb_shared_patches\mqtt-update"
$targetDir = "..\mtb_shared\ota-update\release-v4.5.1\source"

if(Test-Path -Path $sourceDir){
    $patchFiles = Get-ChildItem -Path $sourceDir -File
    if($patchFiles.Count -gt 0){
        foreach($file in $patchFiles){
            $sourceFilePath = Join-Path -Path $sourceDir -ChildPath $file.Name
            $targetFilePath = Join-Path -Path $targetDir -ChildPath $file.Name
            
            if(Test-Path -Path $targetFilePath){
                # Backup original file
                $backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
                Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
                Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Yellow
                
                # Copy file
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] Successfully copied $($file.Name) to $targetFilePath" -ForegroundColor Green
            }else{
                # 新增文件直接复制
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] New file added: $($file.Name) to $targetFilePath" -ForegroundColor Green
            }
        }
        Write-Host "[INFO] All patch operations completed" -ForegroundColor Green
    }else{
        Write-Host "[INFO] No files in mtb_shared_patches directory" -ForegroundColor Yellow
    }
}else{
    Write-Host "[ERROR] Directory not found: $sourceDir" -ForegroundColor Red
}

Write-Host "`n==================== mtb_shared patch completed ====================" -ForegroundColor Green
# ======================== Add files from mtb_shared_patches ========================
Write-Host "`n==================== Start processing files in mtb_shared_patches ====================" -ForegroundColor Green

# Calculate the correct target directory path using relative paths
$sourceDir = ".\mtb_shared_patches\ifx-mcuboot-pse84"
$targetDir = "..\mtb_shared\ifx-mcuboot-pse84\release-v1.1.0\boot\platforms\COMPONENT_PSE84"

if(Test-Path -Path $sourceDir){
    $patchFiles = Get-ChildItem -Path $sourceDir -File
    if($patchFiles.Count -gt 0){
        foreach($file in $patchFiles){
            $sourceFilePath = Join-Path -Path $sourceDir -ChildPath $file.Name
            $targetFilePath = Join-Path -Path $targetDir -ChildPath $file.Name
            
            if(Test-Path -Path $targetFilePath){
                # Backup original file
                $backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
                Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
                Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Yellow
                
                # Copy file
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] Successfully copied $($file.Name) to $targetFilePath" -ForegroundColor Green
            }else{
                # 新增文件直接复制
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] New file added: $($file.Name) to $targetFilePath" -ForegroundColor Green
            }
        }
        Write-Host "[INFO] All patch operations completed" -ForegroundColor Green
    }else{
        Write-Host "[INFO] No files in mtb_shared_patches directory" -ForegroundColor Yellow
    }
}else{
    Write-Host "[ERROR] Directory not found: $sourceDir" -ForegroundColor Red
}

Write-Host "`n==================== mtb_shared patch completed ====================" -ForegroundColor Green

# ======================== Add files from mtb_shared_patches ========================
Write-Host "`n==================== Start processing files in mtb_shared_patches ====================" -ForegroundColor Green

# Calculate the correct target directory path using relative paths
$sourceDir = ".\mtb_shared_patches\font"
$targetDir = "..\mtb_shared\lvgl\v9.2.0\src\font"

if(Test-Path -Path $sourceDir){
    $patchFiles = Get-ChildItem -Path $sourceDir -File
    if($patchFiles.Count -gt 0){
        foreach($file in $patchFiles){
            # Filter out Windows alternate data stream files (Zone.Identifier)
            if($file.Name -like "*Zone.Identifier"){
                continue
            }
            
            $sourceFilePath = Join-Path -Path $sourceDir -ChildPath $file.Name
            $targetFilePath = Join-Path -Path $targetDir -ChildPath $file.Name
            
            if(Test-Path -Path $targetFilePath){
                # Backup original file
                $backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
                Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
                Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Yellow
                
                # Copy file
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] Successfully copied $($file.Name) to $targetFilePath" -ForegroundColor Green
            }else{
                # 新增文件直接复制
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] New file added: $($file.Name) to $targetFilePath" -ForegroundColor Green
            }
        }
        Write-Host "[INFO] All patch operations completed" -ForegroundColor Green
    }else{
        Write-Host "[INFO] No files in mtb_shared_patches directory" -ForegroundColor Yellow
    }
}else{
    Write-Host "[ERROR] Directory not found: $sourceDir" -ForegroundColor Red
}

Write-Host "`n==================== mtb_shared patch completed ====================" -ForegroundColor Green

# ======================== Add files from mtb_shared_patches ========================
Write-Host "`n==================== Start processing files in mtb_shared_patches ====================" -ForegroundColor Green

# Calculate the correct target directory path using relative paths
$sourceDir = ".\mtb_shared_patches\WHD"
$targetDir = "..\mtb_shared\wifi-host-driver\latest-v5.X\WHD\COMPONENT_WIFI6\resources\firmware\COMPONENT_55500\COMPONENT_SM"

if(Test-Path -Path $sourceDir){
    $patchFiles = Get-ChildItem -Path $sourceDir -File
    if($patchFiles.Count -gt 0){
        foreach($file in $patchFiles){
            $sourceFilePath = Join-Path -Path $sourceDir -ChildPath $file.Name
            $targetFilePath = Join-Path -Path $targetDir -ChildPath $file.Name
            
            if(Test-Path -Path $targetFilePath){
                # Backup original file
                $backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
                Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
                Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Yellow
                
                # Copy file
                Copy-Item -Path $sourceFilePath -Destination $targetFilePath -Force
                Write-Host "[SUCCESS] Successfully copied $($file.Name) to $targetFilePath" -ForegroundColor Green
            }else{
                Write-Host "[ERROR] File does not exist: $targetFilePath" -ForegroundColor Red
            }
        }
        Write-Host "[INFO] All patch operations completed" -ForegroundColor Green
    }else{
        Write-Host "[INFO] No files in mtb_shared_patches directory" -ForegroundColor Yellow
    }
}else{
    Write-Host "[ERROR] Directory not found: $sourceDir" -ForegroundColor Red
}

Write-Host "`n==================== mtb_shared patch completed ====================" -ForegroundColor Green

