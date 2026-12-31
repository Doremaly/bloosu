param($File)
Add-Type -AssemblyName System.Windows.Forms
$form = New-Object System.Windows.Forms.Form -Property @{ FormBorderStyle = "None"; StartPosition = "Manual"; Left = 0; Top = 0; Width = 60; Height = 60; TopMost = $true; ShowInTaskbar = $false }
$files = New-Object System.Collections.Specialized.StringCollection
[void]$files.Add($File)
$data = New-Object System.Windows.Forms.DataObject
$data.SetFileDropList($files)
$form.Add_MouseDown({ [void]$form.DoDragDrop($data, "Copy"); $form.Close() })
$form.Show(); $form.Hide(); $form.Show()
[System.Windows.Forms.Application]::Run($form)
