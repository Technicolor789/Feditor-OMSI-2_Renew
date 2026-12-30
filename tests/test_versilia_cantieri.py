h=open('include/omsi/versilia_cantieri.hpp').read()
for s in ['ShipyardHull','NurseryGreenhouse','shipyard','greenhouse','64','82800','nocollision']:
    assert s in h, s
print('versilia cantieri ok')
