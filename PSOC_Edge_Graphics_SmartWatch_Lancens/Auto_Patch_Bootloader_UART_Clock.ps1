<#
.SYNOPSIS
    Bootloader UART Clock Divider Patch Tool
    
.DESCRIPTION
    Automatically patch MCUBoot platform_common.c to fix UART baud rate issue.
    Reads actual CLK_HF10 frequency and calculates correct divider dynamically.
    
.PARAMETER Remove
    Remove the patch code and restore original behavior
    
.EXAMPLE
    .\Auto_Patch_Bootloader_UART_Clock.ps1
    Apply the UART clock fix patch
    
.EXAMPLE
    .\Auto_Patch_Bootloader_UART_Clock.ps1 -Remove
    Remove the patch code
    
.NOTES
    Run this script from PSOC_Edge_Graphics_SmartWatch_Lancens root directory
#>
param(
    [switch]$Remove
)

# ======================== Configuration ========================
$targetFilePath = "..\mtb_shared\ifx-mcuboot-pse84\release-v1.1.0\boot\platforms\COMPONENT_PSE84\platform_common.c"

# Markers for the patch code
$patchStartMarker = "/* BOOTLOADER_UART_FIX_START */"
$patchEndMarker = "/* BOOTLOADER_UART_FIX_END */"

# Keyword to detect if patch already exists
$patchDetectionKeyword = "uint32_t hf10_freq = Cy_SysClk_ClkHfGetFrequency(10U)"

# Anchor code - insert after this line
$anchorCode = "Cy_SCB_UART_Enable(CYBSP_DEBUG_UART_HW);"

# The patch code to insert (between markers)
$patchCode = @'
    /* BOOTLOADER_UART_FIX_START */
    /* 
     * Fix UART clock divider for CM33S Bootloader
     * Read actual CLK_HF10 frequency and calculate correct divider
     */
    uint32_t hf10_freq = Cy_SysClk_ClkHfGetFrequency(10U);  /* CLK_HF10 index */
    uint32_t target_baud = 115200U;
    uint32_t oversample = 14U;
    /* Calculate divider: hf10_freq / (divider+1) / oversample = target_baud */
    uint32_t div_val = (hf10_freq + (target_baud * oversample / 2)) / (target_baud * oversample) - 1;
    
    /* Clamp to valid range */
    if (div_val > 65535U) div_val = 65535U;
    if (div_val < 1U) div_val = 1U;
    
    Cy_SysClk_PeriPclkDisableDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM);
    
    Cy_SysClk_PeriPclkSetDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM,
        (uint16_t)div_val);
    
    Cy_SysClk_PeriPclkEnableDivider(
        (en_clk_dst_t)CYBSP_DEBUG_UART_CLK_DIV_GRP_NUM,
        CYBSP_DEBUG_UART_CLK_DIV_HW,
        CYBSP_DEBUG_UART_CLK_DIV_NUM);
    /* BOOTLOADER_UART_FIX_END */
'@

# ======================== Main Script ========================
Write-Host "`n==================== Bootloader UART Clock Patch Tool ====================" -ForegroundColor Green

# Check if target file exists
if (-not (Test-Path -Path $targetFilePath)) {
    Write-Host "[ERROR] Target file not found: $targetFilePath" -ForegroundColor Red
    Write-Host "[CHECK] Please confirm the script is run from PSOC_Edge_Graphics_SmartWatch_Lancens root directory!" -ForegroundColor Red
    exit 1
}

# Read file content
$fileContent = Get-Content -Path $targetFilePath -Encoding UTF8 -Raw

# Check if patch already exists (by detection keyword)
$patchExists = $fileContent -match [regex]::Escape($patchDetectionKeyword)

# ======================== Remove Mode ========================
if ($Remove) {
    Write-Host "[MODE] Remove patch mode selected" -ForegroundColor Yellow
    
    if (-not $patchExists) {
        Write-Host "[INFO] Patch not found in file, nothing to remove" -ForegroundColor Yellow
        exit 0
    }
    
    # Backup original file
    $backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
    Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
    Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Green
    
    # Try to remove by markers first (for patches applied by this script)
    if ($fileContent -match [regex]::Escape($patchStartMarker)) {
        $pattern = [regex]::Escape($patchStartMarker) + "[\s\S]*?" + [regex]::Escape($patchEndMarker)
        $newContent = [regex]::Replace($fileContent, $pattern, "", [System.Text.RegularExpressions.RegexOptions]::Singleline)
        Write-Host "[INFO] Removed patch by markers (START/END)" -ForegroundColor Green
    } else {
        # Fallback: remove by detecting the patch block (for manually applied patches)
        # Find and remove lines containing hf10_freq, target_baud, oversample, div_val, and the divider calls
        Write-Host "[INFO] Markers not found, using keyword-based removal" -ForegroundColor Yellow
        $lines = Get-Content -Path $targetFilePath -Encoding UTF8
        $newLines = @()
        $skipMode = $false
        $skipKeywords = @("hf10_freq", "target_baud", "oversample", "div_val", "Fix UART clock divider", "Calculate divider:", "Clamp to valid range")
        
        foreach ($line in $lines) {
            $shouldSkip = $false
            
            # Check if line contains any skip keywords
            foreach ($keyword in $skipKeywords) {
                if ($line -match $keyword) {
                    $shouldSkip = $true
                    break
                }
            }
            
            # Also skip empty comment lines that are part of the patch block
            if ($line.Trim() -match "^/\*\s*\*\s*$" -and $skipMode) {
                $shouldSkip = $true
            }
            
            # Detect start of patch block
            if ($line -match "hf10_freq") {
                $skipMode = $true
            }
            
            # Detect end of patch block (Cy_SysClk_PeriPclkEnableDivider line with semicolon)
            if ($skipMode -and $line.Trim() -match "Cy_SysClk_PeriPclkEnableDivider.*;") {
                $shouldSkip = $true
                $skipMode = $false
                continue
            }
            
            if (-not $shouldSkip) {
                $newLines += $line
            }
        }
        
        $newContent = $newLines -join "`r`n"
        Write-Host "[INFO] Removed patch by keyword detection" -ForegroundColor Green
    }
    
    # Write back
    $newContent | Set-Content -Path $targetFilePath -Encoding UTF8 -Force
    
    Write-Host "[SUCCESS] Patch removed successfully!" -ForegroundColor Green
    Write-Host "`n==================== Script Execution Completed ====================" -ForegroundColor Green
    exit 0
}

# ======================== Apply Mode ========================
Write-Host "[MODE] Apply patch mode selected" -ForegroundColor Green

if ($patchExists) {
    Write-Host "[INFO] Patch already exists in file (detected keyword: hf10_freq = Cy_SysClk_ClkHfGetFrequency)" -ForegroundColor Yellow
    Write-Host "[INFO] Use -Remove parameter if you want to remove the existing patch" -ForegroundColor Yellow
    exit 0
}

# Check if anchor code exists
if (-not ($fileContent -match [regex]::Escape($anchorCode))) {
    Write-Host "[ERROR] Anchor code not found: $anchorCode" -ForegroundColor Red
    Write-Host "[ERROR] Cannot determine where to insert patch code" -ForegroundColor Red
    exit 1
}

# Backup original file
$backupFilePath = $targetFilePath + "_backup_" + (Get-Date -Format "yyyyMMddHHmmss")
Copy-Item -Path $targetFilePath -Destination $backupFilePath -Force
Write-Host "[INFO] Original file backed up to: $backupFilePath" -ForegroundColor Green

# Insert patch code after anchor line
$lines = Get-Content -Path $targetFilePath -Encoding UTF8
$newLines = @()
$patchInserted = $false

foreach ($line in $lines) {
    $newLines += $line
    
    # Check if this is the anchor line
    if ((-not $patchInserted) -and ($line.Trim() -eq $anchorCode)) {
        # Determine indentation from anchor line
        $indent = ""
        if ($line -match "^(\s*)") {
            $indent = $matches[1] + "    "  # Add extra 4 spaces for the patch content
        }
        
        # Insert patch lines with proper indentation
        $patchLines = $patchCode -split "`r?`n"
        foreach ($patchLine in $patchLines) {
            if ($patchLine.Trim() -eq "") {
                $newLines += ""
            } else {
                $newLines += $indent + $patchLine.Trim()
            }
        }
        
        $patchInserted = $true
        Write-Host "[SUCCESS] Patch code inserted after: $anchorCode" -ForegroundColor Green
    }
}

# Write modified content
$newLines | Set-Content -Path $targetFilePath -Encoding UTF8 -Force

if ($patchInserted) {
    Write-Host "`n==================== Script Execution Completed ====================" -ForegroundColor Green
    Write-Host "[INFO] Bootloader UART clock fix applied successfully!" -ForegroundColor Green
    Write-Host "[INFO] The patch will dynamically calculate divider based on actual CLK_HF10 frequency" -ForegroundColor Green
} else {
    Write-Host "`n[WARNING] Patch was not inserted (anchor line may have been missed)" -ForegroundColor Yellow
}

Write-Host "`n[INFO] You can now compile the Bootloader project`n" -ForegroundColor Cyan
