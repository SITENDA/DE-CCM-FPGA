function f = mpsoc_funcs(x, func_num)
% x is dim × pop_size
% func_num selects which cost function to evaluate (like FPGA enum)

[dim, pop] = size(x);
f = zeros(1, pop);

for k = 1:pop
    xx = x(:,k);
    switch func_num

        case 1 % SPHERE
            f(k) = sum(xx.^2);

        case 2 % SCHWEFEL 1.2
            s = 0;
            for i = 1:dim
                s = s + (sum(xx(1:i)))^2;
            end
            f(k) = s;

        case 3 % SCHWEFEL 2.21
            absx = abs(xx);
            f(k) = sum(absx) + prod(absx);

        case 4 % SCHWEFEL 2.22
            absx = abs(xx);
            f(k) = sum(absx) + prod(absx);

        case 5 % ROSENBROCK
            s = 0;
            for i = 1:dim-1
                t1 = xx(i+1) - xx(i)^2;
                t2 = xx(i) - 1;
                s = s + 100*(t1^2) + t2^2;
            end
            f(k) = s;

        case 6 % DIXON–PRICE
            term1 = (xx(1)-1)^2;
            term2 = (2*xx(2)^2) - xx(1);
            f(k) = term1^2 + 2*(term2^2);

        case 7 % RASTRIGIN
            A = 10;
            f(k) = A*dim + sum(xx.^2 - A*cos(2*pi*xx));

        case 8 % ACKLEY
            sum_sq = sum(xx.^2) / dim;
            sum_cos = sum(cos(2*pi*xx)) / dim;
            f(k) = -20*exp(-0.2*sqrt(sum_sq)) ...
                   - exp(sum_cos) + 20 + exp(1);

        otherwise
            error('Unknown function number');
    end
end
end
