# IFJ2025

## Predtym ako zacnes nieco robit treba vytvorit vetvu v ktorej budes pracovat

### Vytvorenie a zaroven prepnutie sa do novej vetvy
git checkout -b nazov-vetvy

### Stiahnutie posledných zmien z GitHubu, ale do cistej vetvy, kde niesu ziadne zmeny!!!
git pull origin main

### Odoslanie zmien na GitHub
git add .
git commit -m "Do uvodzoviek napis co si robil"
git push origin main

#### Prve pouzitie novo vytvorenej vetvy
git add . 
git commit -m "Do uvodzoviek napis co si robil"
git push -u origin nazov-vetvy

##### Pre pripad ze mas rozpracovany kod, ale potrebujes stiahnut najnovsie zmeny z GitHubu alebo iba upratat
##### Ukaze rozpracovane zmeny, urobi stash, spravi pull z mainu, aplikuje stash
git status
git stash
git pull origin main
git stash pop
