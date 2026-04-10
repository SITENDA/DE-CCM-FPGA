function [lb, ub] = get_bounds(func_num)

switch func_num
    case 1 % SPHERE
        lb = -5.12; ub = 5.12;

    case 2 % SCHWEFEL 1.2
        lb = -100; ub = 100;

    case 3 % SCHWEFEL 2.21
        lb = -10; ub = 10;

    case 4 % SCHWEFEL 2.22
        lb = -10; ub = 10;

    case 5 % ROSENBROCK
        lb = -2.048; ub = 2.048;

    case 6 % DIXON PRICE
        lb = -10; ub = 10;

    case 7 % RASTRIGIN
        lb = -5.12; ub = 5.12;

    case 8 % ACKLEY
        lb = -32.768; ub = 32.768;

    otherwise
        error("Unknown function number");
end
end
