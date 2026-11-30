$xmlPath = "docx_temp/word/document.xml"
[xml]$xml = Get-Content $xmlPath -Encoding UTF8
$ns = New-Object System.Xml.XmlNamespaceManager($xml.NameTable)
$ns.AddNamespace("w", "http://schemas.openxmlformats.org/wordprocessingml/2006/main")

$tables = $xml.SelectNodes("//w:tbl", $ns)
for ($i = 0; $i -lt 3; $i++) {
    Write-Host "`n=== Table $($i+1) ==="
    $rows = $tables[$i].SelectNodes(".//w:tr", $ns)
    foreach ($r in $rows) {
        $cells = $r.SelectNodes(".//w:tc", $ns)
        $cellTexts = @()
        foreach ($c in $cells) {
            $cellTexts += $c.InnerText.Trim()
        }
        Write-Host ($cellTexts -join " | ")
    }
}
