param(
    [Parameter(Mandatory)][ValidatePattern('^COM[1-9][0-9]*$')][string]$Port,
    [switch]$Development
)
& "$PSScriptRoot/build.ps1" -Development:$Development -UploadPort $Port
