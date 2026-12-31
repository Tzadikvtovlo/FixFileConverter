# File Converter בתפריט הראשי של Windows 11

תוסף קטן לתוכנה [File Converter](https://github.com/Tichau/FileConverter), שמציג אותה ישירות בתפריט הקליק הימני של Windows 11, בלי "הצג אפשרויות נוספות".

## מה זה נותן
- פריט **File Converter** בתפריט הראשי, עם תת-תפריט של הפורמטים המתאימים לקבצים שנבחרו.
- רכיב מקורי (C++) במקום רכיב התפריט המקורי, שגורם לאיטיות.
- הפורמטים נקראים מההגדרות של File Converter. שינוי שם מופיע בתפריט מיד.

## דרישות
- Windows 11 בגרסת x64.
- File Converter מותקן, ושהופעל לפחות פעם אחת.
- "מצב מפתחים" (Developer Mode) פעיל. נדרשת הרשאת מנהל כדי להפעיל אותו.

## התקנה
מורידים מעמוד [Releases](../../releases/latest) אחד מהשניים:
- `FileConverterMenu-Setup.exe` - מריצים, מאשרים, ומקבלים הודעה בסיום.
- `FileConverterMenu.zip` - מחלצים ומריצים את `Install.bat`.

## הסרה
בהגדרות Windows, תחת "אפליקציות", מסירים את **File Converter Menu**. אפשר גם להריץ את `Uninstall.bat`.

## חשוב לדעת
- הקבצים אינם חתומים. ייתכן ש-SmartScreen או Smart App Control יזהירו או יחסמו.
- התוסף חוסם את רכיב התפריט המקורי של File Converter, ולכן הוא לא יופיע בתפריט הקלאסי. ההסרה מחזירה אותו.
- בקבצי וידאו רשימת הפורמטים ארוכה. אפשר למחוק פורמטים בהגדרות של File Converter.

## תודות
- [File Converter](https://github.com/Tichau/FileConverter) מאת Tichau.
- הרעיון נולד בעקבות תיקון שפורסם בפורום מתמחים טופ.
